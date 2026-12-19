// Detachable R6.4 display bezel and carrier support, in mm. Fit study only.
// In the assembly, Z=0 is the inner face of the front panel, +Z faces the user.
// Import with "use" to skip the independent STL export selector at the bottom.

// Four shared bezel/panel/support bolts sit outside the 108 x 72 panel window.
module display_anchor_cuts(front_th=3.5) {
    for (x=[-58,58], y=[-23,34])
        translate([x,y,-15.1]) cylinder(d=3.4,h=front_th+17.2,$fn=56);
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

// Mirror this half across X=0. The open waist leaves a side cable passage.
// Z=-15 seats the carrier. Z=-10.45 is the display rear pad plane.
module _display_side() {
    // Outboard spine and the two standoff wings, printed flat on the bed.
    _display_pad(57.75,6,-15,8.5,76,4.55,2);
    for (y=[-31,37])
        hull() {
            // Taper to a 6 mm land at the pilot to leave space for TP1.
            translate([46.5,y,-15]) cylinder(r=3,h=4.55,$fn=56);
            translate([58,y,-15]) cylinder(r=4,h=4.55,$fn=56);
        }
    // Lower display pad lies beyond the carrier edge. Keep its center open
    // for the display flex and the lower USB service path.
    _display_pad(53.5,-27,-15,6.2,8,4.55,0.8);
    // Fixed-height columns take the clamp force between panel and support.
    for (y=[-23,34])
        _display_pad(57.75,y,-11,8.5,10,11,1.4);
    // Short end fences constrain the display without enclosing either edge.
    _display_pad(54.5,-28.7,-11,8,2.8,11,0.6);
    _display_pad(54.5,42.65,-11,8,2.7,11,0.6);
}

// The four pilot holes follow the Remote KiCad carrier's 93 x 68 pattern.
// The carrier is centered at Y=3, independently of the display at Y=7.
module _display_support() {
    difference() {
        union() {
            _display_side();
            mirror([1,0,0]) _display_side();
            _display_pad(0,42.65,-15,117,2.7,4.55,0.8);
        }
        display_anchor_cuts();
        for (x=[-46.5,46.5], y=[-31,37])
            translate([x,y,-15.1]) cylinder(d=2.5,h=5,$fn=48);
    }
}

// Place both detachable parts, leaving all fasteners, pads and electronics separate.
module display_mount(front_th=3.5) {
    color("#364956") _display_bezel(front_th);
    color("#dd9c47") _display_support();
}

// Lay the outer face on the bed, preserving all hole locations by symmetry.
module display_bezel_print(front_th=3.5) {
    translate([0,0,front_th+2]) rotate([0,180,0]) _display_bezel(front_th);
}

// Lay the carrier seats on the bed so the columns build upward.
module display_support_print() {
    translate([0,0,15]) _display_support();
}

part="bezel";
if (part=="bezel") display_bezel_print();
else if (part=="support") display_support_print();
else assert(false,"Choose bezel or support");
