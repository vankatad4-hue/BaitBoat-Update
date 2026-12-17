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
import xml.etree.ElementTree as ET

from carrier_model import boat, remote
from engineering_audit import adapter_target, audit_connections, contact_for, housing

HERE = Path(__file__).resolve().parent
BOARDS = (("boat", boat), ("remote", remote))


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
                "Candidate AWG", "Nominal insulation OD mm", "Carrier end"]]
    for key, factory in BOARDS:
        _, _, parts, _ = factory()
        for part in sorted(parts, key=lambda a: a.ref):
            population = "DNP" if part.dnp else "PCB pad" if part.ref.startswith("TP") else "Fit candidate"
            mate = housing(part)
            crimp = contact_for(mate) if mate else None
            # Leave the H8-dependent supply cavity empty. The other conductors
            # are a planning count only, not permission to power the bus.
            held = {1} if (key, part.ref) == ("remote", "J1") else set()
            counts = [crimp.terminal, len(part.nets) - len(held), len(held)] if crimp else [""] * 3
            bom.append([key, part.ref, part.value, part.footprint, population, mate, *counts])
            if part.ref.startswith("J"):
                for pin, net in enumerate(part.nets, 1):
                    target, evidence = adapter_target(key, part.ref, pin, net)
                    label = f"{key.upper()}-{part.ref}" if mate else ""
                    wire = [""] * 4
                    if pin in held:
                        wire[-1] = "HOLD - leave empty pending H8 and supply verification"
                    elif crimp:
                        wire = [crimp.terminal, crimp.awg, f"{crimp.od_mm:.2f}", "Candidate"]
                        if (key, part.ref) == ("remote", "J1"):
                            # H8 also powers the external SDA/SCL pull-ups via H7.
                            wire[-1] = "Candidate - keep J1 unplugged pending H8 3V3 and backfeed checks"
                    harness.append([key, part.ref, part.value, pin, net or "NC", target, evidence, mate, label, *wire])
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
