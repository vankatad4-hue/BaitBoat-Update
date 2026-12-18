"""Export review tables and verify the checked-in KiCad 10 design files."""
import argparse
import csv
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from typing import NamedTuple
import xml.etree.ElementTree as ET

from carrier_model import boat, remote
from engineering_audit import adapter_target, audit_connections, contact_for, housing

HERE = Path(__file__).resolve().parent
BOARDS = (("boat", boat), ("remote", remote))


class CablePlan(NamedTuple):
    """Tie an adapter proposal to its reviewed carrier housing and mating hold."""
    housing: str
    transition: str
    check: str


# The AWG and OD columns apply only at the carrier. Keep factory leads intact
# and select the transition hardware for BOTH wire sizes after inspection.
# The carrier README links the manufacturer drawings behind these proposals.
NRF = CablePlan("VHR-7N", "VH to radio header adapter",
                "Check pin 1, 3V3_RF and CE default low. Leave IRQ unused.")
E22 = CablePlan("VHR-8N", "VH to E22 breakout, no direct pad wiring",
                "Confirm ground pads, logic levels and board-specific pins 5-8.")
KEYS = CablePlan("XHP-9", "Switch bank with shared return",
                 "Check individual closures to GND and isolate unused terminals.")
CABLES = {
    "BOAT-J3": CablePlan("VHR-6N", "Retain SH1.0 six-wire lead via separate VH transition",
                         "Check both wire sizes, pin order, UART levels and compass pull-ups."),
    "BOAT-J4": CablePlan("XHP-4", "XH to GY-91 header by label",
                         "Check 3.3 V headroom at VIN. Leave the 3V3 output isolated."),
    "BOAT-J5": CablePlan("XHP-4", "XH to INA231 logic header by label",
                         "Verify VCC, address 0x40 and separate voltage sense wiring."),
    "BOAT-J6": CablePlan("XHP-4", "Retain PH2.0 six-wire lead via four-wire XH adapter",
                         "Verify SCL/SDA reversal. Insulate INTA (5) and INTB (6) separately."),
    "BOAT-J7": NRF,
    "BOAT-J8": E22,
    "BOAT-J9": CablePlan("VHR-2N", "Regulated 5V_MAIN feed",
                         "Check polarity and protection. Open JP1 before USB."),
    "BOAT-J10": CablePlan("XHP-2", "Regulated 3V3_RF feed",
                          "Check polarity, protection and radio peak load."),
    "BOAT-J11": CablePlan("PHR-2", "Regulated 3V3_SENSOR feed",
                          "Check polarity and backfeed with the DevKit unpowered."),
    "REMOTE-J1": CablePlan("XHP-4", "Waveshare H7 to XH with cavity 1 empty",
                           "Keep J1 unplugged. Verify H8 at 3.3 V, capacity and signal backfeed."),
    "REMOTE-J2": CablePlan("PHR-4", "Left joystick to PH",
                           "Check 3.3 V compatibility, axis range and polarity. Exclude switch."),
    "REMOTE-J3": CablePlan("ZHR-4", "Right joystick to ZH",
                           "Check 3.3 V compatibility, axis range and polarity. Exclude switch."),
    "REMOTE-J4": KEYS._replace(housing="XHP-5"),
    "REMOTE-J5": KEYS,
    "REMOTE-J6": CablePlan("XHP-15", "XH split to JP5, JP2 and JP6",
                           "Verify 0x20, pin 1 on each branch and STOP continuity."),
    "REMOTE-J7": CablePlan("XHP-6", "XH split to JP5 and JP2",
                          "Verify 0x21, CE output and separate OK input."),
    "REMOTE-J8": CablePlan("XHP-8", "XH split to JP2 and JP1",
                          "Verify 0x4A via ADDR to SDA locally, SJ1 open and A+ isolated."),
    "REMOTE-J9": NRF,
    "REMOTE-J10": CablePlan("PHR-8", "PH split to JP2 and JP1",
                            "Verify 0x28 and JP4 pull-ups. Exclude JP1.5 and JP1.6."),
    "REMOTE-J11": CablePlan("XHP-10", "XH to selected bridge by label",
                            "Check 3.3 V input path, 0x48, crystal and GPIO0-3 access."),
    "REMOTE-J12": E22,
    "REMOTE-J13": CablePlan("VHR-4N", "Separate regulated feeds with common return",
                            "Check rail separation, polarity and combined return current."),
    "REMOTE-J14": CablePlan("VHR-2N", "VH to verified Waveshare 5 V input only",
                            "Exclude Waveshare battery J5. Verify USB isolation and polarity."),
}


def cable_endpoint(label, net, target, evidence):
    """Resolve reference pins or project roles without guessing unselected parts."""
    # The Waveshare drawings number the interface connectors. Verify the
    # actual orientation at both ends of a factory lead before mating it.
    if label == "BOAT-J6":
        pin = {"3V3_SENSOR": 1, "GND": 2, "I2C_SDA": 3, "I2C_SCL": 4}[net]
        return f"Waveshare 15391 H3/H4 pin {pin} ({target})", "Vendor schematic"
    if label == "REMOTE-J1":
        pin, signal = {"3V3_LOGIC": (1, "I2C_VCC isolated"), "GND": (2, "GND"),
                       "I2C_SDA": (3, "D_SDA"), "I2C_SCL": (4, "D_SCL")}[net]
        return f"Waveshare H7 pin {pin} ({signal})", "Vendor schematic"
    if evidence != "Unmapped":
        return target, evidence
    # These are functions only. Exact module pins and mating parts are open.
    if label in ("BOAT-J9", "BOAT-J10", "BOAT-J11", "REMOTE-J13"):
        role = "Regulator return" if net == "GND" else f"Regulator output {net}"
    elif label == "REMOTE-J14":
        role = "Display return" if net == "GND" else "Display 5 V input"
    elif label in ("REMOTE-J2", "REMOTE-J3"):
        role = {"3V3_LOGIC": "Joystick supply", "GND": "Joystick return"}.get(net)
        if not role:
            role = f"{net} potentiometer wiper"
    elif label in ("REMOTE-J4", "REMOTE-J5"):
        role = "Common switch return" if net == "GND" else f"{net} switch to GND"
    else:
        raise ValueError(f"{label} missing module endpoint for {net}")
    return role, "Project role only"


def csv_text(rows):
    """Produce stable, platform-independent CSV text."""
    stream = io.StringIO(newline="")
    csv.writer(stream, lineterminator="\n").writerows(rows)
    return stream.getvalue()


def tables():
    """Build the BOM and connector schedule from the same model as the CAD."""
    bom = [["Board", "Reference", "Value", "Footprint", "Population", "Candidate cable housing",
            "Candidate contact", "Planned contacts", "Held cavities"]]
    harness = [["Board", "Reference", "Interface", "Pin", "Net", "Endpoint target", "Evidence",
                "Candidate cable housing", "Label both ends", "Candidate contact",
                "Candidate AWG", "Nominal insulation OD mm", "Carrier end",
                "Module transition", "Mating status", "Check before mating"]]
    planned = set()
    for key, factory in BOARDS:
        _, _, parts, _ = factory()
        for part in sorted(parts, key=lambda a: a.ref):
            population = "DNP" if part.dnp else "PCB pad" if part.ref.startswith("TP") else "Fit candidate"
            mate = housing(part)
            crimp = contact_for(mate) if mate else None
            label = f"{key.upper()}-{part.ref}" if mate else ""
            plan = CABLES.get(label)
            if mate:
                if not plan or plan.housing != mate or label in planned:
                    raise ValueError(f"{label} needs a new module transition review for {mate}")
                planned.add(label)
            # Leave the H8-dependent supply cavity empty. The other conductors
            # are a planning count only, not permission to power the bus.
            held = {1} if (key, part.ref) == ("remote", "J1") else set()
            counts = [crimp.terminal, len(part.nets) - len(held), len(held)] if crimp else [""] * 3
            bom.append([key, part.ref, part.value, part.footprint, population, mate, *counts])
            if part.ref.startswith("J"):
                for pin, net in enumerate(part.nets, 1):
                    target, evidence = adapter_target(key, part.ref, pin, net)
                    wire = [""] * 4
                    module = [""] * 3
                    if plan:
                        target, evidence = cable_endpoint(label, net, target, evidence)
                        status = "HOLD - unplugged" if label == "REMOTE-J1" else "HOLD - unverified"
                        module = [plan.transition, status, plan.check]
                    if pin in held:
                        wire[-1] = "HOLD - leave empty pending H8 and supply verification"
                    elif crimp:
                        wire = [crimp.terminal, crimp.awg, f"{crimp.od_mm:.2f}", "Candidate"]
                        if (key, part.ref) == ("remote", "J1"):
                            # H8 also powers the external SDA/SCL pull-ups via H7.
                            wire[-1] = "Candidate - keep J1 unplugged pending H8 3V3 and backfeed checks"
                    harness.append([key, part.ref, part.value, pin, net or "NC", target, evidence, mate, label,
                                    *wire, *module])
    if planned != CABLES.keys():
        raise ValueError(f"Missing carrier plugs for {sorted(CABLES.keys() - planned)}")
    return {"BOM.csv": csv_text(bom), "HARNESS.csv": csv_text(harness)}


def check_tables(write):
    """Write generated tables on request or reject stale checked-in tables."""
    for name, content in tables().items():
        path = HERE / name
        if write:
            path.write_text(content, encoding="utf-8", newline="")
        elif not path.exists() or path.read_text(encoding="utf-8") != content:
            raise RuntimeError(f"Stale {name}; run review.py --write-tables")


def run_cli(cli, *args):
    """Run KiCad and preserve its diagnostic output if the command fails."""
    result = subprocess.run([cli, *map(str, args)], capture_output=True, text=True, errors="replace")
    if result.returncode:
        raise RuntimeError(f"KiCad exited {result.returncode}: {result.stdout}\n{result.stderr}")


def verify_board(cli, key, factory, temp):
    """Check ERC, DRC, schematic parity and every schematic pin against the model."""
    name, _, parts, _ = factory()
    base = HERE / key / name
    erc, drc, netlist = (temp / f"{key}-{suffix}" for suffix in ("erc.json", "drc.json", "net.xml"))
    run_cli(cli, "sch", "erc", "--severity-all", "--format", "json", "-o", erc, base.with_suffix(".kicad_sch"))
    run_cli(cli, "pcb", "drc", "--schematic-parity", "--severity-all", "--format", "json", "-o", drc, base.with_suffix(".kicad_pcb"))
    run_cli(cli, "sch", "export", "netlist", "--format", "kicadxml", "-o", netlist, base.with_suffix(".kicad_sch"))
    e, d = (json.loads(path.read_text(encoding="utf-8-sig")) for path in (erc, drc))
    counts = {"ERC": sum(len(s.get("violations", [])) for s in e["sheets"]),
              **{k: len(d.get(k, [])) for k in ("violations", "unconnected_items", "schematic_parity")}}
    if any(counts.values()):
        raise RuntimeError(f"{key} failed KiCad checks: {counts}")
    actual = {}
    for net in ET.parse(netlist).findall("./nets/net"):
        for node in net.findall("node"):
            actual[(node.attrib["ref"], node.attrib["pin"])] = net.attrib["name"]
    expected = {(part.ref, str(i)): "/" + net if net else f"unconnected-({part.ref}-Pad{i})"
                for part in parts for i, net in enumerate(part.nets, 1)}
    if actual != expected:
        differences = [(pin, expected.get(pin), actual.get(pin)) for pin in sorted(expected.keys() | actual.keys())
                       if expected.get(pin) != actual.get(pin)]
        raise RuntimeError(f"{key} schematic/model mismatch: {differences[:12]}")
    print(f"{key}: ERC 0, DRC 0, unconnected 0, parity 0, {len(expected)} pins match")


def write_previews(cli, temp):
    """Export and normalize front assembly views from the checked PCB files."""
    for key, factory in BOARDS:
        name, _, _, _ = factory()
        folder = HERE / key
        output = temp / "assembly_preview.svg"
        run_cli(cli, "pcb", "export", "svg", "--mode-single", "--layers", "F.Fab,F.SilkS,Edge.Cuts",
                "--sketch-pads-on-fab-layers", "--fit-page-to-board", "--page-size-mode", "2",
                "--exclude-drawing-sheet", "-o", output, folder / f"{name}.kicad_pcb")
        content = "\n".join(line.rstrip() for line in output.read_text(encoding="utf-8-sig").splitlines()) + "\n"
        content = re.sub(r"<title>.*?</title>", f"<title>{name} assembly preview</title>", content, count=1)
        ET.fromstring(content)
        (folder / "assembly_preview.svg").write_text(content, encoding="utf-8", newline="\n")


def main():
    """Verify with KiCad CLI or refresh the two review tables."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-tables", action="store_true")
    parser.add_argument("--contracts-only", action="store_true", help="Check tables and firmware contracts without KiCad")
    parser.add_argument("--write-previews", action="store_true", help="Refresh assembly SVGs after successful KiCad checks")
    parser.add_argument("--cli", default=os.environ.get("KICAD_CLI") or shutil.which("kicad-cli"))
    args = parser.parse_args()
    errors = audit_connections(boat()[2], remote()[2])
    if errors:
        raise SystemExit("\n".join(errors))
    check_tables(args.write_tables)
    if args.write_tables:
        return
    if args.contracts_only:
        print("PASS: carrier tables and firmware connection contracts")
        return
    if not args.cli:
        parser.error("Set KICAD_CLI or pass --cli to KiCad 10's kicad-cli")
    with tempfile.TemporaryDirectory(prefix="flytec-carrier-") as temp:
        for key, factory in BOARDS:
            verify_board(args.cli, key, factory, Path(temp))
        if args.write_previews:
            write_previews(args.cli, Path(temp))


if __name__ == "__main__":
    main()
