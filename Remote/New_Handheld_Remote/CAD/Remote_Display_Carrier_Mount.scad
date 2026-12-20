// Detachable R6.4 display bezel and carrier support, in mm. Fit study only.
// In the assembly, Z=0 is the inner face of the front panel, +Z faces the user.
// Import with "use" to skip the independent STL export selector at the bottom.

// Splay the M3 anchors away from the USB-C plugs. Keep the four factory
// bosses at Y -23/+37 and the carrier pilot rows at Y -31/+37.
function _anchor_y(boss_y) = boss_y + (boss_y>0 ? 3 : -3);
function _bridge_pitch() = sqrt(9*9+3*3);

// Four shared bezel/panel/support bolts sit outside the 108 x 72 panel window.
module display_anchor_cuts(front_th=3.5) {
    for (x=[-58,58], y=[-23,37])
        translate([x,_anchor_y(y),-30.1]) cylinder(d=3.4,h=front_th+32.2,$fn=56);
}

// Rounded prism specified by its center in plan and bottom Z.
module _display_pad(x,y,z,w,h,t,r) {
    translate([x,y,z]) linear_extrude(height=t)
        offset(r=r,$fn=48) square([w-2*r,h-2*r],center=true);
}

// The step enters the existing cutout with 0.4 mm clearance at each edge.
// Keep a 0.35 mm pad space ahead of the nominal uncompressed glass envelope.
module _display_bezel(front_th) {
    assert(front_th > 1, "Bezel requires a recessed front panel");
    difference() {
        union() {
            _display_pad(0,7,front_th,124,74,2,3);
            _display_pad(0,7,0.35,107.2,71.2,front_th-0.25,1.3);
        }
        display_anchor_cuts(front_th);
        // A short straight register sets the 100 x 62 clear opening. The
        // outward flare gives fingers more room at the active area edges.
        translate([0,7,0.2]) linear_extrude(height=0.9)
            square([100,62],center=true);
        translate([0,7,1]) linear_extrude(height=front_th+1.1,scale=[105/100,67/62])
            square([100,62],center=true);
    }
}

// Four identical bridges sit on the manufacturer's M2.5 seats at depth
// 12.5. The outer column bears on the panel, away from the glass.
// Local origin: centre of the factory screw on the bridge's rear face.
module display_bridge_print() {
    pitch = _bridge_pitch();
    difference() {
        union() {
            // The narrow web clears the corner of the upper overmold.
            // Both full circular lands retain their 6.8 mm OD.
            cylinder(d=6.8,h=4,$fn=72);
            translate([0,-2.85,0]) cube([pitch,5.7,4]);
            translate([pitch,0,0]) cylinder(d=6.8,h=16.5,$fn=72);
        }
        translate([0,0,-0.1]) cylinder(d=2.9,h=4.2,$fn=48);
        translate([pitch,0,-0.1]) cylinder(d=3.4,h=16.7,$fn=56);
    }
}

// Model the 2023-12-13 Waveshare STEP in the display frame. The module
// features are separate bounds, not a solid block filling the plug passages.
module display_reference() {
    color("#408589") translate([0,7,-0.95]) cube([106.1,67.8,1.9],center=true);
    color("#3f494f") translate([-0.05,7.065,-4.4]) cube([105.42,67.07,5],center=true);
    color("#107867") translate([0,7,-7.7]) cube([106.02,68.02,1.6],center=true);
    color("#d6aa59") for(x=[-49,49],y=[-23,37])
        translate([x,y,-12.5]) cylinder(d=5.5,h=4,$fn=48);
    color("#d9e3eb") for(row=[[8.064,52.805],[28.034,52.934]])
        translate([row[1]-7.71,row[0]-4.79,-11.8]) cube([7.71,9.58,3.3]);
    color("#d4dfe3") for(row=[[3.732,10],[20.6,8],[14.6,6],[-2.983,6]])
        translate([-52.473,row[0],-16.9]) cube([5,row[1],8.4]);
    color("#aaaeb8") translate([-36.855,23.514,-10.35]) cube([16.1,15.003,1.85]);
    color("#252f40") translate([14.823,15.474,-11.6]) cube([18,25.5,3.1]);
    color("#efe7cc") translate([-51.532,-12.18,-13.5]) cube([8.633,8.179,5]);
}

// The carrier sits at depth 30. A removable frame leaves access to all
// four factory screws after removing the PCB and the four long bolts.
module _display_side() {
    // Outboard spine and the two standoff wings, printed flat on the bed.
    _display_pad(57.75,6,-30,8.5,76,4.55,2);
    for (y=[-31,37])
        hull() {
            // Taper to a 6 mm land at the pilot to leave space for TP1.
            translate([46.5,y,-30]) cylinder(r=3,h=4.55,$fn=56);
            translate([58,y,-30]) cylinder(r=4,h=4.55,$fn=56);
        }
    for (y=[-23,37])
        _display_pad(58,_anchor_y(y),-26,7.6,7.6,9.5,1.4);
}

// The four pilot holes follow the Remote KiCad carrier's 93 x 68 pattern.
// The carrier is centered at Y=3, independently of the display at Y=7.
module _display_support() {
    difference() {
        union() {
            _display_side();
            mirror([1,0,0]) _display_side();
            _display_pad(0,42.65,-30,117,2.7,4.55,0.8);
        }
        display_anchor_cuts();
        for (x=[-46.5,46.5], y=[-31,37])
            translate([x,y,-30.1]) cylinder(d=2.5,h=5,$fn=48);
    }
}

// Rotate a single printed bridge in plane at each of the four seats.
module _display_bridges() {
    color("#66bdc2") for(s=[-1,1],y=[-23,37])
        translate([s*49,y,-16.5])
            rotate([0,0,atan2(_anchor_y(y)-y,9*s)]) display_bridge_print();
}

// Keep fasteners, compliant pads and electronics separate from print solids.
module display_mount(front_th=3.5) {
    color("#364956") _display_bezel(front_th);
    _display_bridges();
    color("#dd9c47") _display_support();
}

// Rear view. Only the exploded preview separates the parts. The last plate
// shows the bare logic carrier outline and its four clearance holes.
module display_stack_preview(front_th=3.5) {
    rotate([0,180,0]) {
        color("#364956") translate([0,0,26]) _display_bezel(front_th);
        display_reference();
        translate([0,0,-25]) _display_bridges();
        color("#dd9c47") translate([0,0,-48]) _display_support();
        color("#225877") translate([0,0,-117]) difference(){
            translate([0,3,-0.8]) cube([100,75,1.6],center=true);
            for(x=[-46.5,46.5],y=[-31,37])
                translate([x,y,-2]) cylinder(d=3.2,h=3,$fn=48);
        }
    }
}

// Lay the outer face on the bed, preserving all hole locations by symmetry.
module display_bezel_print(front_th=3.5) {
    translate([0,0,front_th+2]) rotate([0,180,0]) _display_bezel(front_th);
}

// Lay the carrier seats on the bed so the columns build upward.
module display_support_print() {
    translate([0,0,30]) _display_support();
}

part="bezel";
if (part=="bezel") display_bezel_print();
else if (part=="support") display_support_print();
else if (part=="bridge") display_bridge_print();
else assert(false,"Choose bezel, support or bridge");
