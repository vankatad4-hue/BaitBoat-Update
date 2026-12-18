// Flytec V080 Remote R6.4 — compact left utility column + right 2x4 action bank
// Front Power above display; OK remains the bottom-left position of right bank.
// Provisional concept dimensions only, not manufacturing release.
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
usb_w=15.5; usb_h=8.5; usb_z=54;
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
 }
}
module cap(rel=false){cylinder(d=rel?13.8:13.3,h=2.4);translate([0,0,2.4]) cylinder(d=rel?10.8:10.6,h=4.5);}
module screen_mock(){
 translate([0,screen_y,70.3]) color("#101c2a") linear_extrude(1.5) offset(r=3) square([screen_w-2,screen_h-2],center=true);
 // Separate the two preview panes from the status strip to avoid shared faces.
 translate([-26,screen_y+6,71.85]) color("#1977a8") cube([51,screen_h-20,0.5],center=true);
 translate([26,screen_y+6,71.85]) color("#092d50") cube([51,screen_h-20,0.5],center=true);
 translate([0,screen_y-26,71.85]) color("#286073") cube([103,10,0.5],center=true);
}
module joystick(){cylinder(d=31,h=2.4);translate([0,0,2.4]) sphere(d=19);translate([0,0,8]) cylinder(d=10,h=11);translate([0,0,18]) sphere(d=19);}

// Approximate interior layout visualization (component envelope placeholders).
module block(x,y,w,h,z=4,t=5,col="#91b7a5"){
 translate([x,y,z]) color(col) cube([w,h,t],center=true);
}
module internal_layout(){
 // Z is measured from the outside of the rear floor. These are assumed
 // occupied volumes, not production components or mounting features.
 block(0,screen_y,106.1,67.8,rear_h-5,10,"#78b89a");
 block(0,3,100,75,rear_h-24.8,19.6,"#168b76");
 for(s=[-1,1]) block(s*stick_x,stick_y,40,40,rear_h-12,24,"#b7c2d0");
 // Primary nRF PA/LNA and backup E22 radio near antenna exits
 block(-119,17,42,26,10,10,"#7c9bd0"); // review-rf: nrf
 block(126,21,26,16,10,10,"#7c9bd0"); // review-rf: e22
 // Lower pack and power zone
 block(0,-61,84,42,26,42,"#a5aab0"); // review-envelope: battery
 block(-65,-74,30,20,11,12,"#e0b477"); // review-envelope: charge
 block(62,-62,24,38,11,12,"#e0b477"); // review-envelope: converter
 block(-65,-50,30,12,11,12,"#e0b477"); // review-envelope: distribution
}

module assembly(){
 color("#27323c") rear();translate([0,0,rear_h+.25]) color("#303942") front();
 screen_mock();
 for(side=[-1,1]) translate([side*stick_x,stick_y,70.35]) color("#171d23") joystick();
 left_bank() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 release_keys() translate([0,0,70.35]) color("#b9534a") cap(true);
 lower_right_aux() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 ok_position() translate([0,0,70.35]) color("#c6cbd0") cap(false);
 translate([0,power_y,70.35]) color("#d34a48") cap(false);
}
if(part=="front") front(); else if(part=="rear") rear(); else if(part=="assembly") assembly(); else if(part=="buttons") assembly(); else if(part=="internal") internal_layout();

