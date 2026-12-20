"""Generate review schematics and connected PCBs from carrier_model.py.

Run with KiCad's Python (pcbnew required). The simple four-layer grid router
uses conservative pad bounds. KiCad ERC/DRC and netlist comparison are still
required after generation. These files are engineering drafts, not fab files.
"""
import argparse
import heapq
import math
import os
from pathlib import Path
import uuid

import pcbnew as p
from carrier_model import boat, remote, mounting_holes
from ground_pour import add_ground_pour
from power_routing import boat_feed_routes, widen_power_tracks

HERE = Path(__file__).resolve().parent
NS = uuid.UUID("bce4c67a-0840-46be-8f5a-08c8852c9f49")
LAYERS = (p.F_Cu, p.In1_Cu, p.In2_Cu, p.B_Cu)
STEP = 0.25
CLEARANCE = 0.20
VIA_DIAMETER = 0.80
VIA_DRILL = 0.40
MARGIN = 0.04


def ident(*args):
    """Return a stable UUID for a generated schematic object."""
    return str(uuid.uuid5(NS, "/".join(map(str, args))))


def q(value):
    """Quote a KiCad string without relying on platform shell escaping."""
    return '"' + str(value).replace('\\', '\\\\').replace('"', '\\"') + '"'


def xy(x, y):
    """Format millimetres for KiCad's text format."""
    return f"{x:.4f} {y:.4f}"


def vector(x, y):
    """Convert millimetres to a KiCad position."""
    return p.VECTOR2I(p.FromMM(x), p.FromMM(y))


def symbol_name(part):
    """Select the generated symbol for a part."""
    return part.kind if part.kind in ("R", "C") else f"Conn_{len(part.nets):02d}"


def symbol_pins(name):
    """Return pin numbers and library coordinates in millimetres."""
    if name in ("R", "C"):
        return [("1", -5.08, 0), ("2", 5.08, 0)]
    count = int(name.split("_")[1])
    return [(str(i + 1), -17.78, (count - 1) * 1.27 - i * 2.54)
            for i in range(count)]


def symbol_definition(name, qualified=False):
    """Make a passive connector or component symbol with numbered pins."""
    title = "Flytec:" + name if qualified else name
    pins = symbol_pins(name)
    if name == "R":
        graphic = '(rectangle (start -2.54 1.016) (end 2.54 -1.016) (stroke (width 0.254) (type default)) (fill (type none)))'
    elif name == "C":
        graphic = ' '.join(f'(polyline (pts (xy {x} 2.54) (xy {x} -2.54)) (stroke (width 0.254) (type default)) (fill (type none)))' for x in (-0.762, 0.762))
    else:
        half = (len(pins) - 1) * 1.27 + 2.54
        graphic = f'(rectangle (start -12.7 {half}) (end 12.7 {-half}) (stroke (width 0.254) (type default)) (fill (type background)))'
    pin_defs = []
    for number, x, y in pins:
        angle = 180 if x > 0 else 0
        length = 2.54 if name in ("R", "C") else 5.08
        pin_defs.append(f'(pin passive line (at {xy(x, y)} {angle}) (length {length}) '
                        f'(name {q("~")} (effects (font (size 1 1)))) '
                        f'(number {q(number)} (effects (font (size 1 1)))))')
    return (f'(symbol {q(title)} (pin_names (offset 0) (hide yes)) '
            f'(in_bom yes) (on_board yes) '
            f'(property "Reference" {q(name if name in ("R", "C") else "J")} (at 0 3.81 0) (effects (font (size 1.27 1.27)))) '
            f'(property "Value" {q(name)} (at 0 -3.81 0) (effects (font (size 1.27 1.27)))) '
            f'(symbol {q(name + "_0_1")} {graphic}) '
            f'(symbol {q(name + "_1_1")} {" ".join(pin_defs)}))')


def write_symbols(all_parts):
    """Write the project library used by the embedded schematic symbols."""
    names = sorted({symbol_name(part) for part in all_parts})
    library = '(kicad_symbol_lib (version 20231120) (generator "flytec")\n' + '\n'.join(symbol_definition(n) for n in names) + '\n)\n'
    (HERE / "Flytec.kicad_sym").write_text(library, encoding="utf-8")


def write_schematic(name, parts, folder):
    """Lay out symbols and named wires, with explicit no-connect markers."""
    root = ident(name, "root")
    names = sorted({symbol_name(part) for part in parts})
    lines = [f'(kicad_sch (version 20231120) (generator "flytec") (uuid {q(root)}) (paper "A2")',
             f'(title_block (title {q(name.replace("_", " ") + " - REVIEW DRAFT")}) (rev "R1-DRAFT"))',
             '(lib_symbols', *(symbol_definition(n, True) for n in names), ')']
    # Balance the symbol heights across four columns on an A2 sheet.
    bottoms = [32.0] * 4
    for part in sorted(parts, key=lambda a: (-(len(a.nets) if a.kind == "connector" else 2), a.ref)):
        col = min(range(4), key=lambda i: bottoms[i])
        x = (80 + 115 * col) * 1.27
        sym = symbol_name(part)
        half = (len(part.nets) - 1) * 1.27 + 2.54 if sym.startswith("Conn_") else 2.54
        y = math.ceil((bottoms[col] + half + 7.62) / 1.27) * 1.27
        bottoms[col] = y + half + 8.89
        if bottoms[col] > 397:
            raise ValueError(f"Schematic column overflow at {part.ref}")
        sid = ident(name, part.ref)
        top = y - half
        lines += [f'(symbol (lib_id {q("Flytec:" + sym)}) (at {xy(x, y)} 0) (unit 1) '
                  f'(in_bom {"no" if part.ref.startswith("TP") else "yes"}) (on_board yes) '
                  f'(dnp {"yes" if part.dnp else "no"}) (uuid {q(sid)})',
                  f'(property "Reference" {q(part.ref)} (at {xy(x, top - 5.08)} 0) (effects (font (size 1.27 1.27))))',
                  f'(property "Value" {q(part.value)} (at {xy(x, top - 2.54)} 0) (effects (font (size 1.27 1.27))))',
                  f'(property "Footprint" {q(part.footprint)} (at {xy(x, y)} 0) (effects (font (size 1 1)) (hide yes)))']
        for number, _, _ in symbol_pins(sym):
            lines.append(f'(pin {q(number)} (uuid {q(ident(name, part.ref, "pin", number))}))')
        lines.append(f'(instances (project {q(name)} (path {q("/" + root)} (reference {q(part.ref)}) (unit 1)))))')
        for number, dx, dy in symbol_pins(sym):
            px, py = x + dx, y - dy
            net = part.nets[int(number) - 1]
            if net is None:
                lines.append(f'(no_connect (at {xy(px, py)}) (uuid {q(ident(name, part.ref, "nc", number))}))')
                continue
            # Connect labels on short wires so every named net is inspectable.
            end = px + (20.32 if dx > 0 else -25.4)
            lines.append(f'(wire (pts (xy {xy(px, py)}) (xy {xy(end, py)})) (stroke (width 0) (type default)) (uuid {q(ident(name, part.ref, "wire", number))}))')
            angle = 180 if dx > 0 else 0
            lines.append(f'(label {q(net)} (at {xy(end, py)} {angle}) (effects (font (size 1 1)) (justify {"right" if angle else "left"} bottom)) (uuid {q(ident(name, part.ref, "label", number))}))')
    lines.append(')\n')
    (folder / f"{name}.kicad_sch").write_text('\n'.join(lines), encoding="utf-8")
    (folder / "sym-lib-table").write_text('(sym_lib_table (version 7) (lib (name "Flytec")(type "KiCad")(uri "${KIPRJMOD}/../Flytec.kicad_sym")(options "")(descr "Flytec carrier symbols")))\n', encoding="utf-8")
    project = folder / f"{name}.kicad_pro"
    if not project.exists():
        # Preserve reviewed KiCad design rules when regenerating the schematic.
        project.write_text('{"meta":{"filename":' + q(name + ".kicad_pro") + ',"version":1}}\n',
                           encoding="utf-8")


def kicad_library_root():
    """Find standard footprints beside KiCad's installed Python interpreter."""
    import sys
    if os.environ.get("FLYTEC_KICAD_FOOTPRINTS"):
        return Path(os.environ["FLYTEC_KICAD_FOOTPRINTS"])
    root = Path(sys.executable).resolve().parent.parent / "share" / "kicad" / "footprints"
    if not root.exists():
        root = Path(os.environ.get("KICAD10_FOOTPRINT_DIR", "/usr/share/kicad/footprints"))
    return root


def make_board(name, size, parts, keepouts):
    """Place the selected footprints and attach every pad to its schematic net."""
    board = p.BOARD()
    board.SetCopperLayerCount(4)
    board.GetDesignSettings().SetBoardThickness(p.FromMM(1.6))
    board.GetDesignSettings().m_MinClearance = p.FromMM(CLEARANCE)
    nets = {}
    for net in sorted({n for part in parts for n in part.nets if n}):
        item = p.NETINFO_ITEM(board, "/" + net)
        board.Add(item)
        nets[net] = item
    pad_records = []
    for part in parts:
        lib, fp_name = part.footprint.split(":", 1)
        fp = p.FootprintLoad(str(kicad_library_root() / (lib + ".pretty")), fp_name)
        if fp is None:
            raise ValueError(f"Missing footprint {part.footprint}")
        fp.SetFPID(p.LIB_ID(lib, fp_name))
        fp.SetReference(part.ref)
        fp.SetValue(part.value)
        fp.SetPosition(vector(part.x, part.y))
        fp.SetOrientationDegrees(part.angle)
        fp.SetPath(p.KIID_PATH("/" + ident(name, part.ref)))
        fp.SetDNP(part.dnp)
        if part.ref.startswith("TP"):
            fp.SetExcludedFromBOM(True)
        board.Add(fp)
        for pad in fp.Pads():
            number = pad.GetNumber()
            if not number or not number.isdigit():
                continue
            idx = int(number) - 1
            if idx >= len(part.nets):
                raise ValueError(f"Unexpected pad {part.ref}.{number}")
            net = part.nets[idx]
            if net:
                pad.SetNet(nets[net])
            else:
                # KiCad assigns an individual net to each explicit no-connect.
                nc_name = f"unconnected-({part.ref}-Pad{number})"
                nc = p.NETINFO_ITEM(board, nc_name)
                board.Add(nc)
                pad.SetNet(nc)
            box = pad.GetBoundingBox()
            pos = pad.GetPosition()
            layers = tuple(i for i, layer in enumerate(LAYERS) if pad.IsOnLayer(layer))
            if layers:
                pad_records.append({"net": net, "x": p.ToMM(pos.x), "y": p.ToMM(pos.y),
                    "box": (p.ToMM(box.GetLeft()), p.ToMM(box.GetTop()), p.ToMM(box.GetRight()), p.ToMM(box.GetBottom())),
                    "layers": layers, "ref": f"{part.ref}.{number}"})
        # Put references on fabrication rather than crowding the copper-side legend.
        fp.Reference().SetTextSize(vector(0.8, 0.8))
        fp.Reference().SetTextThickness(p.FromMM(0.12))
        fp.Reference().SetLayer(p.F_Fab)
        if part.ref.startswith("J"):
            positions = [pad.GetPosition() for pad in fp.Pads() if pad.GetNumber()]
            cx = sum(p.ToMM(pos.x) for pos in positions) / len(positions)
            cy = sum(p.ToMM(pos.y) for pos in positions) / len(positions)
            if part.ref in ("J1", "J2") and name.startswith("Boat_"):
                cy += 2.5
            elif name.startswith("Boat_") and part.ref == "J7":
                cy += 6.8
            elif name.startswith("Boat_") and part.ref == "JP1":
                cx, cy = 3.0, 64.25
            else:
                cy -= 5.5
            legend = p.PCB_TEXT(board)
            legend.SetText(part.ref)
            legend.SetTextSize(vector(0.9, 0.9))
            legend.SetTextThickness(p.FromMM(0.15))
            legend.SetLayer(p.F_SilkS)
            legend.SetPosition(vector(cx, cy))
            board.Add(legend)
        elif part.ref.startswith("TP"):
            legend = p.PCB_TEXT(board)
            legend.SetText(part.ref)
            legend.SetTextSize(vector(0.8, 0.8))
            legend.SetTextThickness(p.FromMM(0.13))
            legend.SetLayer(p.F_SilkS)
            if name.startswith("Boat_") and part.ref == "TP8":
                legend.SetPosition(vector(part.x + 0.25, part.y + 2.5))
            else:
                legend.SetPosition(vector(part.x, part.y - 2.4))
            board.Add(legend)
    outline = p.PCB_SHAPE(board)
    outline.SetShape(p.SHAPE_T_RECT)
    outline.SetStart(vector(0, 0))
    outline.SetEnd(vector(*size))
    outline.SetLayer(p.Edge_Cuts)
    outline.SetWidth(p.FromMM(0.05))
    board.Add(outline)
    if name.startswith("Boat_"):
        # Nominal DevKit body only. The exact purchased revision needs a fit check.
        body = p.PCB_SHAPE(board)
        body.SetShape(p.SHAPE_T_RECT)
        body.SetStart(vector(5.13, 4.3))
        body.SetEnd(vector(67.87, 29.7))
        body.SetLayer(p.F_Fab)
        body.SetWidth(p.FromMM(0.15))
        board.Add(body)
    for i, (x, y) in enumerate(mounting_holes(name, size)):
        fp = p.FootprintLoad(str(kicad_library_root() / "MountingHole.pretty"), "MountingHole_3.2mm_M3")
        fp.SetFPID(p.LIB_ID("MountingHole", "MountingHole_3.2mm_M3"))
        fp.SetReference(f"H{i+1}")
        fp.SetValue("M3")
        fp.SetPosition(vector(x, y))
        fp.Reference().SetLayer(p.F_Fab)
        fp.SetAttributes(fp.GetAttributes() | p.FP_BOARD_ONLY)
        board.Add(fp)
        # The hole and its mounting clearance are obstacles on every layer.
        pad_records.append({"net": None, "x": x, "y": y, "box": (x-1.6, y-1.6, x+1.6, y+1.6),
                            "layers": (0, 1, 2, 3), "ref": f"H{i+1}"})
    for box in keepouts:
        # A rule area preserves the provisional antenna reserve in the board file.
        zone = p.ZONE(board)
        zone.SetIsRuleArea(True)
        zone.SetLayerSet(p.LSET.AllCuMask())
        zone.SetDoNotAllowTracks(True)
        zone.SetDoNotAllowVias(True)
        zone.SetDoNotAllowZoneFills(True)
        poly = zone.Outline()
        poly.NewOutline()
        x1, y1, x2, y2 = box
        for x, y in ((x1, y1), (x2, y1), (x2, y2), (x1, y2)):
            poly.Append(p.FromMM(x), p.FromMM(y))
        board.Add(zone)
    return board, nets, pad_records


class Router:
    """Route orthogonal tracks and through vias on a conservative 0.25 mm grid."""
    def __init__(self, size, pads, keepouts):
        """Allocate the routing grid and retain physical obstacles in millimetres."""
        self.nx = int(size[0] / STEP) + 1
        self.ny = int(size[1] / STEP) + 1
        self.area = self.nx * self.ny
        self.pads = pads
        self.keepouts = keepouts
        self.segments = []
        self.vias = []
        self.size = size

    def stamp(self, grid, box, inflate=0):
        """Mark grid points inside a rectangle expanded by clearance."""
        x1, y1, x2, y2 = box
        lo_x = max(0, math.ceil((x1-inflate)/STEP))
        hi_x = min(self.nx-1, math.floor((x2+inflate)/STEP))
        lo_y = max(0, math.ceil((y1-inflate)/STEP))
        hi_y = min(self.ny-1, math.floor((y2+inflate)/STEP))
        if lo_x > hi_x or lo_y > hi_y:
            return
        row = b'\1' * (hi_x-lo_x+1)
        for y in range(lo_y, hi_y+1):
            off = y*self.nx + lo_x
            grid[off:off+len(row)] = row

    def obstacles(self, net, width):
        """Build track and via masks from pads, routes and board boundaries."""
        grids = [bytearray(self.area) for _ in LAYERS]
        via = bytearray(self.area)
        edge = 0.55 + width/2
        w, h = self.size
        for grid in grids:
            self.stamp(grid, (0, 0, edge, h))
            self.stamp(grid, (w-edge, 0, w, h))
            self.stamp(grid, (0, 0, w, edge))
            self.stamp(grid, (0, h-edge, w, h))
            for box in self.keepouts:
                self.stamp(grid, box, width/2 + MARGIN)
        for box in self.keepouts:
            self.stamp(via, box, VIA_DIAMETER/2 + MARGIN)
        ve = 0.55 + VIA_DIAMETER/2
        for box in ((0,0,ve,h), (w-ve,0,w,h), (0,0,w,ve), (0,h-ve,w,h)):
            self.stamp(via, box)
        for pad in self.pads:
            for layer in pad["layers"]:
                if pad["net"] != net or pad["net"] is None:
                    # Preserve access for the widest later supply trace as well.
                    self.stamp(grids[layer], pad["box"], CLEARANCE + max(width, 0.50)/2 + MARGIN)
            self.stamp(via, pad["box"], CLEARANCE + VIA_DIAMETER/2 + MARGIN)
        for old_net, layer, x1, y1, x2, y2, old_width in self.segments:
            if old_net != net:
                box = (min(x1,x2), min(y1,y2), max(x1,x2), max(y1,y2))
                self.stamp(grids[layer], box, CLEARANCE + (width+old_width)/2 + MARGIN)
                self.stamp(via, box, CLEARANCE + VIA_DIAMETER/2 + old_width/2 + MARGIN)
        for old_net, x, y in self.vias:
            if old_net != net:
                for grid in grids:
                    self.stamp(grid, (x,y,x,y), CLEARANCE + (width+VIA_DIAMETER)/2 + MARGIN)
                self.stamp(via, (x,y,x,y), CLEARANCE + VIA_DIAMETER + MARGIN)
        return grids, via

    def node(self, x, y, layer):
        """Encode a grid coordinate and copper layer as one integer."""
        return layer*self.area + round(y/STEP)*self.nx + round(x/STEP)

    def decode(self, node):
        """Return grid x, grid y and layer from a node."""
        layer, pos = divmod(node, self.area)
        y, x = divmod(pos, self.nx)
        return x, y, layer

    def find_path(self, pad, tree, grids, via):
        """Find a low-cost connection from a pad to the existing net tree."""
        tx = [self.decode(n)[0] for n in tree]
        ty = [self.decode(n)[1] for n in tree]
        xmin, xmax, ymin, ymax = min(tx), max(tx), min(ty), max(ty)
        def heuristic(x, y):
            """Estimate distance to the bounding box of the connected net tree."""
            return 10*(max(xmin-x, 0, x-xmax) + max(ymin-y, 0, y-ymax))
        queue, cost, parent = [], {}, {}
        for layer in pad["layers"]:
            n = self.node(pad["x"], pad["y"], layer)
            x, y, _ = self.decode(n)
            if not grids[layer][y*self.nx+x]:
                cost[n] = 0
                heapq.heappush(queue, (heuristic(x,y), 0, n))
        while queue:
            _, g, n = heapq.heappop(queue)
            if g != cost[n]:
                continue
            if n in tree:
                path = [n]
                while n in parent:
                    n = parent[n]
                    path.append(n)
                return path[::-1]
            x, y, layer = self.decode(n)
            pos = y*self.nx+x
            choices = []
            for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)):
                xx, yy = x+dx, y+dy
                if 0 <= xx < self.nx and 0 <= yy < self.ny and not grids[layer][yy*self.nx+xx]:
                    preferred = (layer % 2 == 0 and dx != 0) or (layer % 2 == 1 and dy != 0)
                    choices.append((layer*self.area+yy*self.nx+xx, 10 if preferred else 12, xx, yy))
            if not via[pos]:
                for other in range(4):
                    if other != layer and not grids[other][pos]:
                        choices.append((other*self.area+pos, 150, x, y))
            for nn, step_cost, xx, yy in choices:
                ng = g+step_cost
                if ng < cost.get(nn, 10**15):
                    cost[nn], parent[nn] = ng, n
                    heapq.heappush(queue, (ng+heuristic(xx,yy), ng, nn))
        return None

    def add_path(self, net, path, width):
        """Compress a grid path into straight tracks and through vias."""
        points = [self.decode(n) for n in path]
        i = 0
        while i+1 < len(points):
            x, y, layer = points[i]
            xx, yy, ll = points[i+1]
            if ll != layer:
                self.vias.append((net, x*STEP, y*STEP))
                i += 1
                continue
            dx, dy = xx-x, yy-y
            end = i+1
            while end+1 < len(points):
                ax, ay, al = points[end]
                bx, by, bl = points[end+1]
                if al != bl or al != layer or (bx-ax, by-ay) != (dx,dy):
                    break
                end += 1
            ex, ey, _ = points[end]
            self.segments.append((net, layer, x*STEP, y*STEP, ex*STEP, ey*STEP, width))
            i = end

    def fanout(self):
        """Give SMD pads short necks to nearby vias before routing other nets."""
        access = []
        def hits(x, y, box, margin):
            """Test a point against a clearance-expanded obstacle rectangle."""
            a, b, c, d = box
            return a-margin <= x <= c+margin and b-margin <= y <= d+margin
        for pad in self.pads:
            if not pad["net"] or pad["layers"] != (0,):
                access.append(pad)
                continue
            x, y = pad["x"], pad["y"]
            candidates = [(round((x+dx)/STEP)*STEP, round((y+dy)/STEP)*STEP)
                          for dx, dy in ((0,-1.75),(0,1.75),(-1.75,0),(1.75,0),
                                         (-1,-2),(1,2),(1,-2),(-1,2))]
            for vx, vy in candidates:
                if not (1 < vx < self.size[0]-1 and 1 < vy < self.size[1]-1):
                    continue
                foreign = [other["box"] for other in self.pads if other["net"] != pad["net"]]
                foreign += self.keepouts
                radius = VIA_DIAMETER / 2
                foreign += [(a-radius,b-radius,a+radius,b+radius) for n,a,b in self.vias if n != pad["net"]]
                foreign += [(min(a,c)-w/2,min(b,d)-w/2,max(a,c)+w/2,max(b,d)+w/2)
                            for n,l,a,b,c,d,w in self.segments if n != pad["net"] and l == 0]
                if any(hits(vx, vy, box, CLEARANCE+VIA_DIAMETER/2+MARGIN) for box in foreign):
                    continue
                if any(hits(x+(vx-x)*t/40, y+(vy-y)*t/40, box, CLEARANCE+0.125+MARGIN)
                       for t in range(41) for box in foreign):
                    continue
                self.segments.append((pad["net"], 0, x, y, vx, vy, 0.25))
                self.vias.append((pad["net"], vx, vy))
                access.append(dict(pad, x=vx, y=vy, layers=(0,1,2,3)))
                break
            else:
                raise RuntimeError(f"No safe SMD fanout for {pad['ref']}")
        return access

    def route(self):
        """Reserve the isolated Boat feed before routing ground and signal nets."""
        grouped = {}
        for pad in self.fanout():
            if pad["net"]:
                grouped.setdefault(pad["net"], []).append(pad)
        power = {"GND", "5V_MAIN", "DEVKIT_5V", "3V3_RF", "3V3_SENSOR", "3V3_LOGIC", "SYS_5V", "5V_E22"}
        if "DEVKIT_5V" in grouped or "5V_MAIN" in grouped:
            segments, vias = boat_feed_routes(grouped)
            self.segments.extend(segments)
            self.vias.extend(vias)
            del grouped["DEVKIT_5V"], grouped["5V_MAIN"]
        # Connect the broad ground network before dense signal routes can isolate pins.
        ordered = sorted(grouped, key=lambda n: (0 if n == "GND" else 1 if n in power else 2,
                                                  len(grouped[n]), n))
        for net in ordered:
            pads = grouped[net]
            if len(pads) < 2:
                raise ValueError(f"Unconnected single-pad net {net}")
            width = 0.50 if net in power else 0.25
            grids, via = self.obstacles(net, width)
            first = pads[0]
            tree = {self.node(first["x"], first["y"], layer) for layer in first["layers"]}
            pending = pads[1:]
            while pending:
                coords = [self.decode(n) for n in tree]
                pad = min(pending, key=lambda a: min(abs(round(a["x"]/STEP)-x)+abs(round(a["y"]/STEP)-y) for x,y,_ in coords))
                path = self.find_path(pad, tree, grids, via)
                if path is None:
                    raise RuntimeError(f"Routing failed for {net} to {pad['ref']}")
                self.add_path(net, path, width)
                tree.update(path)
                tree.update(self.node(pad["x"], pad["y"], layer) for layer in pad["layers"])
                pending.remove(pad)
            print(f"Routed {net}: {len(pads)} pads", flush=True)
        # A fanout via used only on the front layer is unnecessary. Keep its
        # front trace, which connects the pad to the routed net.
        def needs_via(net, x, y):
            """Retain vias that actually connect to an internal or back-layer track."""
            for n, layer, x1, y1, x2, y2, _ in self.segments:
                if n != net or layer == 0:
                    continue
                if min(x1,x2)-1e-6 <= x <= max(x1,x2)+1e-6 and min(y1,y2)-1e-6 <= y <= max(y1,y2)+1e-6:
                    return True
            return False
        self.vias = list(dict.fromkeys(v for v in self.vias if needs_via(*v)))
        return self.segments, self.vias


def add_routes(board, nets, segments, vias):
    """Write routed copper and vias into the KiCad board."""
    for net, layer, x1, y1, x2, y2, width in segments:
        track = p.PCB_TRACK(board)
        track.SetStart(vector(x1,y1))
        track.SetEnd(vector(x2,y2))
        track.SetLayer(LAYERS[layer])
        track.SetWidth(p.FromMM(width))
        track.SetNet(nets[net])
        board.Add(track)
    for net, x, y in vias:
        via = p.PCB_VIA(board)
        via.SetPosition(vector(x,y))
        via.SetViaType(p.VIATYPE_THROUGH)
        via.SetWidth(p.FromMM(VIA_DIAMETER))
        via.SetDrill(p.FromMM(VIA_DRILL))
        via.SetNet(nets[net])
        board.Add(via)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--board", choices=("boat", "remote", "all"), default="all")
    parser.add_argument("--schematic-only", action="store_true")
    args = parser.parse_args()
    write_symbols(boat()[2] + remote()[2])
    for key, factory in (("boat", boat), ("remote", remote)):
        if args.board not in (key, "all"):
            continue
        name, size, parts, keepouts = factory()
        folder = HERE / key
        folder.mkdir(exist_ok=True)
        write_schematic(name, parts, folder)
        board, nets, pads = make_board(name, size, parts, keepouts)
        if not args.schematic_only:
            segments, vias = Router(size, pads, keepouts).route()
            add_routes(board, nets, segments, vias)
            widened = widen_power_tracks(board, size)
            add_ground_pour(board, size, nets["GND"])
            p.SaveBoard(str(folder / f"{name}.kicad_pcb"), board)
            print(f"Saved {name}: {len(segments)} tracks, {len(vias)} vias, {widened} widened tracks", flush=True)


if __name__ == "__main__":
    main()
