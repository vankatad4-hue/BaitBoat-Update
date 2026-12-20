// Flytec V080 Remote R6.4 — compact left utility column + right 2x4 action bank
// Front Power above display; OK remains the bottom-left position of right bank.
// Provisional concept dimensions only, not manufacturing release.
use <Remote_Display_Carrier_Mount.scad>
part="front"; $fn=72;
W=310; H=209; front_th=3.5;
rear_h=66.5; floor_th=3;
screen_w=108; screen_h=72; screen_y=7;
// Bring both 40 mm square bodies inside the sloped shoulders.
stick_x=97; stick_y=53; stick_hole=25;
button_d=14.2; pitch_x=22.5; pitch_y=22.5; bank_x=100; bank_y=-10;
release_d=18; collar_od=20; collar_h=2;
power_d=18; power_y=55; ok_d=16;
// Candidate shoulder exits clear the 40 mm joystick envelopes; radio modules
// and coax routes still need re-placement against the actual purchased parts.
antenna_x=70; antenna_y=78; antenna_d=8.6;
// Plan-view coax waypoints only. Confirm connector locations and bend radii later.
nrf_coax_via=[-72,26]; e22_coax_via=[72,26];
usb_w=15.5; usb_h=8.5; usb_z=56.5;
// Cradle local origin is the centre of its underside. The protected pack
// is a single removable envelope. All fits are trial dimensions in mm.
pack_w=84; pack_h=42; pack_d=42; pack_y=-61;
tray_base=4; tray_gap=0.6; tray_wall=1.9; tray_high=16;
ear_x=47.5; ear_y=14; strap_x=26; strap_slot=13;
// Off-centre shoulder steps locate the two wings clear of both antennas.
seam_x=70; step_x=60; seam_gap=0.30; bar_y=-7.5;
lid_points=[[87,84],[141,-22],[91,-93]];
outline_pts=[[-143,-48],[-151,-27],[-151,18],[-143,44],[-130,65],[-111,82],[-91,91],[-70,88],[-50,73],[-31,62],[31,62],[50,73],[70,88],[91,91],[111,82],[130,65],[143,44],[151,18],[151,-27],[143,-48],[130,-69],[114,-86],[95,-99],[75,-96],[55,-86],[35,-86],[-35,-86],[-55,-86],[-75,-96],[-95,-99],[-114,-86],[-130,-69]];
module outline(){scale([W/318,H/206]) offset(r=8) polygon(outline_pts);}
module shell(h){linear_extrude(h) outline();}
function bx(side,col) = side*bank_x+(col-.5)*pitch_x;
function by(row) = bank_y-row*pitch_y;
module left_bank(){for(r=[0:3]) translate([-bank_x,by(r),0]) children();}
module release_keys(){for(c=[0:1],r=[0:1]) translate([bx(1,c),by(r),0]) children();}
// Lights, Speed and Back. The larger OK opening occupies row 4, column 1.
module lower_right_aux(){for(c=[0:1],r=[2:3]) if(!(c==0 && r==3)) translate([bx(1,c),by(r),0]) children();}
module ok_position(){translate([bx(1,0),by(3),0]) children();}
// One common pattern drives both the face clearance holes and the blind posts.
module lid_pattern(){
 for(s=[-1,1],p=lid_points) translate([s*p[0],p[1],0]) children();
}
module lid_posts(){
 lid_pattern() difference(){
  union(){
   translate([0,0,floor_th-.1]) cylinder(d=10,h=rear_h-floor_th+.1);
   translate([0,0,floor_th-.1]) cylinder(d1=13,d2=10,h=5);
  }
  translate([0,0,rear_h-12]) cylinder(d=2.5,h=12.1);
 }
}
// No fasteners under the pack. The four mounting ears sit outside its walls.
module tray_pattern(){
 for(s=[-1,1],t=[-1,1]) translate([s*ear_x,t*ear_y,0]) children();
}
module battery_tray(){
 inner_w=pack_w+2*tray_gap; inner_h=pack_h+2*tray_gap;
 outer_w=inner_w+2*tray_wall; outer_h=inner_h+2*tray_wall;
 assert(ear_x-outer_w/2>2.5 && ear_x-outer_w/2<3.5);
 difference(){
  union(){
   linear_extrude(tray_high) offset(r=2) square([outer_w-4,outer_h-4],center=true);
   tray_pattern() cylinder(d=7,h=tray_base);
   for(s=[-1,1], t=[-1,1]) translate([s*(ear_x-2),t*ear_y,tray_base/2])
    cube([4,7,tray_base],center=true);
  }
  translate([-inner_w/2,-inner_h/2,tray_base]) cube([inner_w,inner_h,tray_high]);
  tray_pattern() translate([0,0,-.1]) cylinder(d=2.9,h=tray_base+.2);
  // Two insulating straps run through open underside channels and return
  // over the pack. Reliefs in the long walls leave the full pack width free.
  for(s=[-1,1]){
   translate([s*strap_x,0,.7]) cube([strap_slot,outer_h+1,1.6],center=true);
   for(t=[-1,1]) translate([s*strap_x,t*outer_h/2,tray_high/2])
    cube([strap_slot,5,tray_high+1],center=true);
  }
  // Route the insulated lead toward the charger without pinching it in a corner.
  translate([-outer_w/2,0,tray_high/2+tray_base]) cube([6,14,tray_high],center=true);
 }
}

// Two four-hole backing bars per half-shell for the split option only.
// The X step above each stick prevents mixing up the shoulder edges.
module bar_pattern(){
 for(dx=[-3.5,3.5],dy=[-20,20]) translate([dx,dy,-.1])
  cylinder(d=2.9,h=5);
}
module join_bar(){
 difference(){
  linear_extrude(3) offset(r=2) square([10,48],center=true);
  bar_pattern();
 }
}
module join_pattern(){
 for(s=[-1,1]) translate([s*seam_x,bar_y,0]) children();
}
// Clip against the same seam on each mating part, subtracting half the
// joint allowance on each side so the bar bores line up at assembled width.
module panel_piece(side){
 edge=[[seam_x,-120],[seam_x,50],[step_x,60],[step_x,120]];
 left=[for(i=[len(edge)-1:-1:0]) [-edge[i][0],edge[i][1]]];
 intersection(){
  difference(){children(); join_pattern() bar_pattern();}
  translate([0,0,-1]) linear_extrude(rear_h+2) offset(delta=-seam_gap/2)
   if(side==0) polygon(concat(edge,left));
   else scale([side,1]) polygon(concat(edge,[[180,120],[180,-120]]));
 }
}
module front(){
 difference(){
  shell(front_th);
  // Center the cutter through the panel thickness so the display opening is a true through-cut.
  translate([0,screen_y,front_th/2]) cube([screen_w,screen_h,front_th+.2],center=true);
  for(s=[-1,1]) translate([s*stick_x,stick_y,-.1]) cylinder(d=stick_hole,h=front_th+.2);
  left_bank() translate([0,0,-.1]) cylinder(d=button_d,h=front_th+.2);
  release_keys() translate([0,0,-.1]) cylinder(d=release_d,h=front_th+.2);
  lower_right_aux() translate([0,0,-.1]) cylinder(d=button_d,h=front_th+.2);
  ok_position() translate([0,0,-.1]) cylinder(d=ok_d,h=front_th+.2);
  translate([0,power_y,-.1]) cylinder(d=power_d,h=front_th+.2);
  display_anchor_cuts(front_th);
  lid_pattern() translate([0,0,-.1]) cylinder(d=3.4,h=front_th+.2);
 }
 // Caps are separate moving parts, shown only in the assembly.
 release_keys() translate([0,0,front_th]) difference(){cylinder(d=collar_od,h=collar_h);translate([0,0,-.1]) cylinder(d=17.6,h=collar_h+.2);}
}
module rear(){
 difference(){
  shell(rear_h);
  translate([0,0,floor_th]) linear_extrude(rear_h-floor_th+.1)
   scale([W/318,H/206]) offset(r=5) polygon(outline_pts);
  // Rear-facing bulkheads pass through the floor, below the hollow cavity.
  for(s=[-1,1]) translate([s*antenna_x,antenna_y,-.1])
   cylinder(d=antenna_d,h=floor_th+.2);
  // The straight lower edge is at Y=-86 before the offset and scaling.
  // Cut across the full wall in Y, with the connector above the pack in Z.
  translate([0,(-86-6.5)*H/206,usb_z]) cube([usb_w,10,usb_h],center=true);
  translate([0,pack_y,-.1]) tray_pattern() cylinder(d=2.9,h=floor_th+.2);
 }
 lid_posts();
}
module cap(rel=false){cylinder(d=rel?13.8:13.3,h=2.4);translate([0,0,2.4]) cylinder(d=rel?10.8:10.6,h=4.5);}
module screen_mock(){
 translate([0,screen_y,rear_h-5]) color("#101c2a") cube([106.1,67.8,10],center=true);
 // Simulated graphics stay below the provisional bezel contact plane.
 translate([-24,screen_y+5,rear_h+.06]) color("#1977a8") cube([47,45,.1],center=true);
 translate([24,screen_y+5,rear_h+.06]) color("#092d50") cube([47,45,.1],center=true);
 translate([0,screen_y-23,rear_h+.06]) color("#286073") cube([95,9,.1],center=true);
}
module joystick(){cylinder(d=31,h=2.4);translate([0,0,2.4]) sphere(d=19);translate([0,0,8]) cylinder(d=10,h=11);translate([0,0,18]) sphere(d=19);}

// Approximate interior layout visualization (component envelope placeholders).
module block(x,y,w,h,z=4,t=5,col="#91b7a5"){
 translate([x,y,z]) color(col) cube([w,h,t],center=true);
}
module internal_layout(){
 // Z is measured from the outside of the rear floor. These are assumed
 // occupied volumes, not production components or mounting features.
 translate([0,0,rear_h]) display_reference();
 // PCB and nominal component zone. Cable escape is checked separately.
 block(0,3,100,75,rear_h-39.8,19.6,"#168b76");
 for(s=[-1,1]) block(s*stick_x,stick_y,40,40,rear_h-12,24,"#b7c2d0");
 // Primary nRF PA/LNA and backup E22 radio near antenna exits
 block(-119,17,42,26,10,10,"#7c9bd0"); // review-rf: nrf
 block(126,21,26,16,10,10,"#7c9bd0"); // review-rf: e22
 // Lower pack and power zone
 color("#68839b") translate([0,pack_y,floor_th]) battery_tray();
 block(0,-61,84,42,28,42,"#a5aab0"); // review-envelope: battery
 block(-68.5,-74,30,20,11,12,"#e0b477"); // review-envelope: charge
 block(65.5,-62,24,38,11,12,"#e0b477"); // review-envelope: converter
 block(-68.5,-50,30,12,11,12,"#e0b477"); // review-envelope: distribution
 translate([0,0,rear_h]) display_mount(front_th);
 color("#566d82") lid_posts();
}

module assembly(){
 color("#27323c") rear();translate([0,0,rear_h]) color("#303942") front();
 translate([0,0,rear_h]) display_mount(front_th);
 color("#68839b") translate([0,pack_y,floor_th]) battery_tray();
 screen_mock();
 for(side=[-1,1]) translate([side*stick_x,stick_y,70.35]) color("#171d23") joystick();
 left_bank() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 release_keys() translate([0,0,70.35]) color("#b9534a") cap(true);
 lower_right_aux() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 ok_position() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 translate([0,power_y,70.35]) color("#d34a48") cap(false);
}
// Preview the exact checked shell exports when available. Resolve booleans
// in the interactive fallback too, so clip planes cannot mask adjacent faces.
mesh_dir="";
module split_part(layer,side){
 suffix=["left","centre","right"][side+1];
 if(mesh_dir!="") import(str(mesh_dir,"/",layer,"_",suffix,".stl"),convexity=12);
 else render(convexity=12) panel_piece(side) children();
}
// Only this exploded view separates the parts. Print exports retain assembly XY.
module split_view(){
 face_z=rear_h+145;
 for(s=[-1,0,1]) translate([s*48,0,0]){
  color(s==0?"#445464":"#304557") split_part("rear",s) rear();
  translate([0,0,face_z]) color(s==0?"#8096a8":"#526475") split_part("front",s) front();
 }
 color("#439fb8") translate([0,pack_y,100]) battery_tray();
 color("#e6a349") for(z=[42,face_z-35],s=[-1,1])
  translate([s*(seam_x+24),bar_y,z]) join_bar();
 translate([0,0,face_z]) display_mount(front_th);
}
if(part=="front") front();
else if(part=="rear") rear();
else if(part=="assembly" || part=="buttons") assembly();
else if(part=="internal") internal_layout();
else if(part=="tray") battery_tray();
else if(part=="join_bar") join_bar();
else if(part=="split") split_view();
else if(part=="bezel") display_bezel_print();
else if(part=="support") display_support_print();
else if(part=="bridge") display_bridge_print();
else if(part=="stack") display_stack_preview(front_th);
else for(s=[-1,0,1]){
 suffix=["left","centre","right"][s+1];
 if(part==str("front_",suffix)) panel_piece(s) front();
 if(part==str("rear_",suffix)) panel_piece(s) rear();
}

