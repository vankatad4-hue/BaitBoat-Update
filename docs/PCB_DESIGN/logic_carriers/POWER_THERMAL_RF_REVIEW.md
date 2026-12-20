# Logic-carrier power, thermal and RF review

Review date 2026-12-20. These are planning calculations for the Boat and Remote logic carriers. Sonar remains frozen. Motor and solenoid loads, EKM014 logic, charging, and other off-carrier branches are excluded. The totals cannot size the full Boat battery or establish runtime.

## Power assumptions

The budget assumes simultaneous loads, 85% efficiency for each external conversion path and 25% planning reserve. These values are assumptions. Published values are reference points, not guaranteed peaks. Replace the assumed currents with measurements for the exact modules before selecting supplies.

| Board and rail | Planning load | 25% reserve target | Basis |
| --- | ---: | ---: | --- |
| Boat 5V_MAIN | 1.005 A | 1.2563 A | DevKit 0.750 A and M100 PRO 0.100 A assumed, E22 0.155 A published TX reference |
| Boat 3V3_RF | 0.250 A | 0.3125 A | Assumed allowance for an unidentified nRF PA/LNA module |
| Boat 3V3_SENSOR | 0.100 A | 0.1250 A | Assumed combined sensor and expander allowance |
| Remote SYS_5V | 0.550 A | 0.6875 A | Waveshare 0.450 A published reference plus 0.100 A assumed logic load |
| Remote 5V_E22 | 0.155 A | 0.1938 A | E22 published TX reference |
| Remote 3V3_RF | 0.250 A | 0.3125 A | Assumed nRF PA/LNA allowance |

The Remote model assumes the carrier's 3V3_LOGIC load is supplied through a linear path from SYS_5V. Verify the Waveshare board's actual 3.3 V output capacity and power path. If it cannot supply the bridges, expanders, ADC and controls, provide a separately regulated, reviewed supply and recalculate the budget. The 0.100 A allowance includes these loads. Do not feed two regulator outputs together. The separate 5V_E22 branch can share a qualified upstream 5 V source with SYS_5V only if the harness and protection are redesigned and reviewed for the combined load.

Boat logic output is 6.180 W. At an assumed 9.9 V input and 85% efficiency, external conversion loss is 1.091 W and input current is 0.734 A, or 0.918 A with reserve. Remote logic output is 4.350 W. At an assumed 3.2 V input, conversion loss is 0.768 W and input current is 1.599 A, or 2.00 A with reserve. These input voltages are calculation points. They do not set battery cutoff limits. The Remote internal linear path would dissipate approximately 0.170 W at 0.100 A if the assumed topology applies. This loss is already included in the 5 V load.

The Boat's selected Olimex main converter is listed at 5 V/2 A, and each selected Pololu buck is listed at 3.3 V/1 A. Their nominal ratings exceed the table's planning targets. Confirm sustained output at the actual input voltage, ambient temperature and enclosure conditions. The Remote converters are unselected. A converter switch-current rating does not establish available output current. Confirm startup, transients, dropout, low-battery input current and protection with the selected boards.

## External protection and wiring

**Design study only.** Neither carrier contains the proposed fuses, protection switches, source controller or converters. No physical pack, fuse, wiring or power path is approved. Keep both carriers unpowered.

### Distribution and fault containment

1. **Boat.** Retain [one protected 3S pack bus](../../../Boat/docs/BOAT_R30A_PROTOTYPE_ASSEMBLY_HANDOFF.md). Plan a DC main fuse near the protected positive terminal and a separately fused logic takeoff at distribution. Keep traction, EKM014 VL, solenoids and the switched INA231 sense branch outside this takeoff. Route load returns independently of the carrier to the power distribution reference. No actuator current through J9–J11 or the INA231 shunt.
2. **Remote.** Retain one protected 1S4P pack, a DC fuse close to positive and a keyed service disconnect. Keep a single reviewed charging path on the protected pack side of the discharge switch. Leave the display's battery input empty. The [older onboard boost proposal](../../../Remote/New_Handheld_Remote/PCB/5V_CONTROLLER_POWER_ARCHITECTURE_REVIEW_R1.md) is a different topology. Do not mix it with J14 power. Charging during operation is unresolved and excluded from this budget.
3. **Each logic takeoff.** Evaluate a [TI TPS259474L](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=4) with reverse-polarity and reverse-current blocking, controlled ramp, undervoltage and overvoltage cutoff, and latched breaker response before converter fanout. The device operates from 2.7–23 V. Verify 1S voltage under load and 3S spikes at the input, resistor tolerances, transients, fault clearing and thermal behavior. Limit the Boat input to the narrowest converter window, including the Olimex 16 V maximum. Keep the main fuse and protect any reduced-gauge branches at their split.
4. **Each regulated output.** Provide independent overvoltage cutoff rated for a failed converter and a normally disabled, latched overcurrent switch at the source before the cable. On a rail fault, the proposed external supervisor should inhibit the other interacting rails and hold the system off until deliberate recovery. Check inactive signal pins and provide powered-off isolation where needed. Review every downstream pigtail against the upstream fault energy and add local protection where it is weaker.

### Feed limits

The [calculation](power_budget.py) assumes 9.9 V Boat or 3.2 V Remote **at the converter inputs** and 85% efficiency. Input and output targets include 25% planning reserve. The switch drop uses the unreserved load and the 135 mΩ DBV hot resistance limit. Each candidate external switch uses [TI TPS2553-1 equations 1 and 3 and table 9-2](https://www.ti.com/lit/ds/symlink/tps2553.pdf#page=16) with 1% resistance corners. The thresholds are preliminary switch settings, **never fuse ratings or fault-current bounds**.

| Carrier feed / return | Regulator under review | Input target A | Output target A | ILIM kΩ | Threshold range A | Switch drop mV |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Boat J9.1 / J9.2 | [Olimex 5 V](https://www.olimex.com/Products/Power-Supply/Modules/DCDC6-16-TO5/) | 0.7464 | 1.25625 | 18.7 | 1.2745–1.4788 | 135.7 |
| Boat J10.1 / J10.2 | [Pololu D24V10F3](https://www.pololu.com/product/2830) RF | 0.1225 | 0.3125 | 66.5 | 0.3512–0.4487 | 33.8 |
| Boat J11.1 / J11.2 | Second D24V10F3 for sensors | 0.0490 | 0.1250 | 165 | 0.1395–0.1910 | 13.5 |
| Remote J13.2 / J13.1 | [TPS61023](https://www.ti.com/product/TPS61023) 5 V display study | 1.2638 | 0.6875 | 32.4 | 0.7291–0.8821 | 74.2 |
| Remote J13.3 / J13.1 | [TPS63070](https://www.ti.com/product/TPS63070) 3.3 V RF study | 0.3791 | 0.3125 | 66.5 | 0.3512–0.4487 | 33.8 |
| Remote J13.4 / J13.1 | Separate TPS61023 5 V E22 study | 0.3562 | 0.19375 | 110 | 0.2106–0.2796 | 20.9 |

Olimex supplies a USB-A output. Keep it separate from PC power. The Pololu boards lack reverse-voltage protection. The Remote converter ICs are candidate architectures only. Verify each design's input current, inductor saturation, ripple, dropout, protection and thermal performance at the lowest loaded pack voltage. Never bridge the two Remote 5 V outputs. The shared J13.1 return carries 1.19375 A with reserve. The three upper switch thresholds sum to 1.6105 A before transients. Loss of that one return can divert current into communication or USB wiring. Provide a continuous, unfused return and check its continuity before mating.

**J9 has little margin.** Its minimum modeled trip level is only 18 mA above the reserved load. The [switch current rating](https://www.ti.com/lit/ds/symlink/tps2553.pdf#page=5) falls to 1.2 A above 105 °C junction temperature. At nominal 5 V, subtracting 135.7 mV for the switch and 58.4 mV for the revised DevKit trace pair below leaves about 4.806 V before cable, jumper and contact losses. Check the actual board input specification and inrush. Prefer a lower-resistance stage if the available input margin cannot be demonstrated. Switch drop consumes part of the modeled converter output, so its heat is already included in the conservative enclosure total.

**J14 stays unplugged.** [Waveshare](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3) specifies a 5 V Type-C supply and lists 450 mA consumption. The J13.2 planning load includes a further 100 mA for the hypothetical H7 logic path. A [default USB 2.0 500 mA allowance](https://www.usb.org/sites/default/files/USB%20Type-C%20Spec%20R2.0%20-%20August%202019.pdf#page=34) is below that combined load, and the modeled switch cannot support a 1.5 A source advertisement. Select a compliant source adapter, resolve the port, CC signaling and available current, then rebudget the regulator, switch, return and wiring to cover the advertised capability. A two-wire 5 V lead alone does not provide that interface.

### Standalone Remote USB-C source

**Candidate for a redesigned power module. Keep J1 and J14 unplugged.** The 550 mA display path and 1.19375 A shared return above remain the original comparison case. A separate local source would remove the display current from the carrier. The following adapter, protected branches, interlock and cables are absent from the draft PCB and harness.

- From the fused, protected 1S4P distribution point, evaluate **two independently protected branches** with a common shutdown latch. One supplies only the display USB-C source. The other supplies both radios and a dedicated logic regulator. In this alternative leave carrier J13.2 open and omit the J14 cable entirely. Do not route a new supply into SYS_5V or source it from the programming connector.
- On the display branch compare a [TPS61088 boost](https://www.ti.com/product/TPS61088) with a 5.14 V target, a second [TPS259474L](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=30) at its output for reverse blocking, independent overvoltage cutoff and latched overcurrent, then a [TPS25821](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=14) source-only port. TI's [boost reference, Table 1](https://www.ti.com/lit/ug/tidu917/tidu917.pdf#page=4) demonstrates a 5 V, 3 A case. This study excludes adjustable charging protocols and higher voltages. Confirm the new circuit's available output, inductor current, compensation, ripple and cooling.
- The [TPS25821 source example](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=16) uses CC attach detection. Model CHG high for 1.5 A, EN held off until power is valid, both CC pins routed separately, and FAULT captured by the external shutdown latch. Verify VBUS discharge, detach, both orientations, ESD and fault timing. Use a short passive C-to-C cable requiring no VCONN. The controller's [1.60–1.84 A current limit](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=5) does not protect the upstream boost or replace the pack fuse.

**Comparison at 1.5 A VBUS.** The source budget adds 10 mA for auxiliary loads. Assume a ±2% total boost error including ripple (5.0372–5.2428 V), 45 mΩ output breaker, 15 mΩ local loop and 98 mΩ port switch. These are screening values using the [breaker](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=9) and [switch](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=5) hot resistances at their stated test currents. Confirm the real regulation envelope, fast transients and allowable module voltage. The [4.75 V source floor](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=22) is also used as a provisional design target at the display, whose input tolerance remains unverified.

| Route | Modeled result at the low supply corner |
|---|---|
| Extra carrier path J13.2 → J14.1 and J14.2 → J13.1 | 23.4 mV supply and 270.9 mV return loss. Port falls to **4.5053 V** before harness losses. |
| Local source with its own return | **4.7996 V** at the port. A 25 mΩ cable loop including contacts leaves **4.7621 V** at the display. A 90 mΩ loop leaves 4.6646 V. |

**Cable hold.** The 25 mΩ case leaves 12.1 mV above the provisional display floor. The entire cable and contact loop has a 33.1 mΩ budget. For a sensitivity case use the [USB-IF initial low-level resistance limit](https://www.usb.org/sites/default/files/USB%20Type-C%20Spec%20R2.0%20-%20August%202019.pdf#page=122) of 40 mΩ per contact. Four equal contacts in parallel on each rail at each end give 40 mΩ round trip even before wire resistance, or **4.7396 V** at the display. This is a low-current test reference. Verify the actual loaded cable and transients. Separately, adding the same 17 mV [breaker stress allowance](#boat-j9-margin-study) as on J9 gives **4.7451 V** with the 25 mΩ cable. Both cases miss the trial display target.

Run `power_budget.py --usb-route` with KiCad Python for the [trace-only method](#shared-path-estimate) at 60 °C. Both routes use the same local losses, controller and independent carrier logic below. The extra path adds the USB load to J13 alongside the reserved carrier loads. The GND pour and contact sharing could change the result.

**Output protection hold.** A separate trial 34.6 kΩ upper and 10 kΩ lower divider on the boost output uses the [TPS259474L comparator and leakage limits](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=9). With ±0.1% total resistor error the static cutoff spans 5.2645–5.4665 V. At ±1% it spans 5.1917–5.5436 V, which can trip during normal operation or exceed the [5.50 V controller limit](https://www.ti.com/lit/ds/symlink/tps25821.pdf#page=4). Even the tighter case leaves only 33.5 mV below that limit. Check delay and overshoot. [OVLO recovers automatically](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=26) when voltage falls through the lower threshold (4.7881–4.9886 V in the tighter case). Retain the independent external fault latch for manual restart and verify actual discharge before re-enabling.

**Carrier and I²C.** Keep J13.3 for nRF and J13.4 for E22. Evaluate a separate [TPS63070](https://www.ti.com/product/TPS63070) 3.3 V logic output and 133 kΩ TPS2553-1 study setting (174–234 mA) in a **new keyed adapter**. Its 100 mA carrier allowance plus 20 mA for the carrier side of a bidirectional [ISO1640](https://www.ti.com/lit/ds/symlink/iso1640.pdf#page=14) needs 150 mA with reserve. In the proposed adapter only, the logic feed reaches carrier J1.1 and the local signal ground uses J1.2. The logic load returns to distribution via J13.1. No second regulator return wire through H7. Reserve 20 mA on the display side too, within the 1.5 A USB envelope. The alternative J13.1 target becomes **0.65625 A** (logic 0.150, RF 0.3125, E22 0.19375), with a 0.9623 A sum of upper thresholds. Sending the source through J14 instead raises the reserved J13.1 target to **2.54375 A**.

The [Waveshare H7/H8 reference](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf#page=1) would power only the display side of the interface after verifying H8 at 3.3 V. Separate the two supplies and SDA/SCL pull-up networks. Place ISO1640 side 1 at the short H7 stub, side 2 toward the carrier. Check its [80 pF side 1 limit](https://www.ti.com/product/ISO1640), 0.71 V maximum LOW at the specified load, M1 translation, timing, ground offsets and powered-off states. Do not reuse the original bus calculations without rechecking each side. Both regulators share the pack reference, so this is signal isolation only. Keep the existing J1.1 cavity empty and the complete original plug disconnected.

**Loaded pack screen.** Run `python -B power_budget.py` for the portable comparison. At the high voltage corner, 1.51 A with 25% reserve gives 1.8875 A or 9.8958 W for the boost. The simultaneous carrier target is 2.495 W (1.03125 W nRF, 0.96875 W E22, 0.495 W logic). Each branch assumes 85% converter efficiency, 10 mΩ wiring loop and one 45 mΩ input breaker. Solve I × (Vbus − I × R) = Pout / efficiency separately for both branches. Vbus is the loaded distribution voltage after the pack disconnect. Battery sag, BMS, fuse and upstream wiring losses still require verification.

| Loaded bus | USB boost input | Carrier input | Combined input | USB input trip margin |
|---|---|---|---:|---:|
| 3.0 V | 2.769 V, 4.205 A | 2.945 V, 0.997 A | 5.201 A | +0.164 A |
| 3.2 V | 2.986 V, 3.900 A | 3.149 V, 0.932 A | 4.832 A | +0.469 A |
| 3.5 V | 3.306 V, 3.521 A | 3.453 V, 0.850 A | 4.371 A | +0.848 A |

At 3.0 V the USB boost has just 69 mV above the [TPS61088 2.7 V minimum](https://www.ti.com/lit/ds/symlink/tps61088.pdf#page=5). At 2.93 V it falls below minimum even though the input breaker model still shows positive current margin. Verify startup, loaded undervoltage shutdown and hysteresis independently of overcurrent protection. The PWM feedback reference alone spans 1.186–1.222 V around 1.204 V, nearly ±1.5%. Include resistor errors, bias, mode, load regulation and ripple in the assumed ±2% budget.

The [TPS259474L study](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=30) uses equation 5, 1% RILM and ±10% device error. Trial thresholds are 4.369–5.448 A for 680 Ω at the USB branch input, 1.801–2.245 A for 1.65 kΩ at the carrier branch input and 2.234–2.785 A for 1.33 kΩ after the boost. At 3.2 V a [TPS25810 with 250 mA VCONN](https://www.ti.com/lit/ds/symlink/tps25810.pdf#page=4) raises the reserved USB input to 4.605 A, exceeding the modeled trip floor. Even the TPS25821 case reaches 4.466 A at 75% efficiency. Check the lowest loaded voltage, thermal limits, overvoltage trip tolerance, blanking, inrush and coordinated shutdown with isolated dummy loads. The 3.0 V row has very little startup headroom. No row sets an operating cutoff or qualifies the pack, USB port, fuse, cable or regulator.

#### Lower-loss Remote USB-C candidate

**Hold for an external power module.** A separate [TUSB321AI CC controller](https://www.ti.com/lit/ds/symlink/tusb321ai.pdf#page=9) lets the output TPS259474L act as the sole VBUS switch. Removing the series 98 mΩ TPS25821 saves 147 mV at 1.5 A. This requires extra power, supervision and an independent discharge path. Keep the original J1 and J14 unplugged, J13.2 open and the two protected branches separate.

- Use one TPS61088 for VBUS. On the other branch, add a second TPS61088 solely for controller VDD and VCONN alongside the carrier converters. Connect its return directly to distribution. The alternative J13.1 load stays at 0.65625 A with reserve. Model 10 mA auxiliary load per boost plus the [375 mA maximum VCONN trip threshold](https://www.ti.com/lit/ds/symlink/tusb321ai.pdf#page=6) on the controller boost. This fault allowance does not establish available cable current or voltage. Retain a passive unmarked C-to-C cable.
- Ground MODE on both boosts for [forced PWM](https://www.ti.com/lit/ds/symlink/tps61088.pdf#page=5). Evaluate 32.5 kΩ over 10 kΩ feedback for 5.117 V nominal. Bound every divider resistor independently at ±0.1% including drift, with ±100 nA bias and the relevant reference extremes. Budget another ±25 mV for total line, load, ripple and step errors. Both boosts span **5.0046–5.2297 V** in this model.
- Use [separate TPS259474L dividers](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=9) for each input UVLO (18.5 kΩ over 10 kΩ) and each output OVLO (34.6 kΩ over 10 kΩ). Trial breaker settings for VBUS input, carrier branch input, VBUS output and controller output are respectively 680 Ω (4.369–5.448 A), 1.24 kΩ (2.396–2.987 A), 1.50 kΩ (1.981–2.470 A) and 2.74 kΩ (1.084–1.352 A). Check blanking, fault energy, heat and downstream ratings separately. These thresholds allow transients before disconnect.

Run `python -B power_budget.py` and `python -B power_budget.py --test` for the following checks. Each modeled breaker includes 45 mΩ plus the 17 mV stress allowance. Branch input loops add 10 mΩ each. Local output loops add 15 mΩ each.

| Screen | Trial result and rejection condition |
|---|---|
| Loaded cable including both connectors | **4.8974 V** at the port, **4.7849 V** at the display at 1.5 A. The calculated loop budget is 98.3 mΩ. Require **≤75 mΩ** including aging and temperature to retain 34.9 mV. A 110 mΩ loop gives 4.7324 V. The earlier TPS25821 case gives 4.6871 V at 75 mΩ even before breaker stress. |
| Output protection | Controller VDD reaches a minimum 4.9645 V. Earliest OVLO is 34.8 mV above the high boost corner. At latest trip plus an assumed 20 mV overshoot, only **13.5 mV** remains below 5.50 V. Reject ±1% dividers, ±65 mV regulation error or 40 mV overshoot. Check actual component limits and cutoff delay. |
| Loaded bus | UVLO rises at 3.3653–3.4919 V and falls at 3.0608–3.1866 V. Trial start and run checks use 3.55 V and 3.30 V. At 85% efficiency both branches together need 5.630 A at 3.30 V with reserve. A single shared 5.5 A breaker is undersized. |
| Late shutdown | With 50 mV further sag after the lowest falling threshold, the bus reaches 3.0108 V, drawing a modeled 6.250 A. The USB boost sees 2.7626 V with 165 mA input trip margin. At 150 mV sag it falls below 2.7 V. At 75% efficiency even the 50 mV case exceeds the trip floor. Verify the pack, fuse, BMS, disconnect, common wiring and all converters under simultaneous load. |

**Harness target.** Screen a 100 mm one-way cable with 0.326 mm² effective copper per rail. At 60 °C the [same copper model](power_budget.py) gives 12.2 mΩ round trip. Allowing 50 mΩ for the combined mating contacts leaves about 12.8 mΩ for terminations and other losses. Reject a cable without a demonstrated loaded loop limit, even if its printed current rating is sufficient.

**Attach and detach sequence for bench review**

1. Strap [PORT high with 4.7 kΩ and CURRENT_MODE to VDD through 500 kΩ for the medium setting](https://www.ti.com/lit/ds/symlink/tusb321ai.pdf#page=6) for fixed DFP at 1.5 A. A 10 kΩ strap would advertise an unsupported 3 A. Keep CC1 and CC2 separate. With VDD absent this controller presents Rd on both CC pins, so prevent foreign sources mechanically.
2. Hold VBUS off by default. Require both supplies valid, service interlock closed, no fault, debounced ID low and independently verified discharged VBUS before enabling the output breaker through hardware logic. Use the discharge check only before enable. VBUS_DET cannot establish a discharged bus. Disable on detach. Latch undervoltage, overvoltage, overload, lost supply or VCONN_FAULT low across both branches until deliberate reset.
3. [Equation 4](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=30) suggests 3.3 nF on dVdt for about 0.606 V/ms. At a trial upper 1.2 V/ms, 180 µF total switched capacitance adds 216 mA to 1.51 A, within the 1.8875 A reserve. Verify actual inrush and controller VDD bulk separately. Once isolated from all sources, a switched 330 Ω ±5% bleed ideally takes at most 149.6 ms from 5.50 to 0.50 V. A 330 µF load fails both the surge and provisional 200 ms bleed budgets. Verify discharge also works on loss of control power.
4. Require loaded hot-loop and voltage measurements, both orientations, repeated attach, detach, brownout, forced faults and [USB-IF timing tests](https://www.usb.org/sites/default/files/USB%20Type%20C%20Functional%20Test%20Specification%202023%2002%2023.pdf) before acceptance. The arithmetic cannot establish USB compliance, display limits or hardware readiness.

**Programming isolation.** Assess a single removable power lead into the [Type_C2 candidate](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf#page=1), with its two 5.1 kΩ CC terminations verified against the actual board. Physically block the other port in operation. Use a mechanical interlock requiring removal of the internal USB lead and isolation of the pack and carrier before a PC lead can mate. Verify VBUS absent and no alternate power on signal pins. Use only one verified programming port. A controller disable command alone cannot prevent a second cable or a return through the display. Keep display J5 empty and the external charger disconnected throughout service.

### Power-up and service holds

- **Fuse selection remains open.** Check [Littelfuse selection factors](https://www.littelfuse.com/assetdocs/fuseology-selection-guide?assetguid=fa4aa360-f6c4-4eec-88a6-3d7ec3fe57d5#page=6) against DC voltage, prospective fault current and interrupt rating, thermal derating, startup pulses and the time-current curve. Verify clearing energy against the weakest conductor, connector, trace and cell protection. A current-limited converter can prevent a fuse from opening. The 0.918 A and 2.00 A input estimates exclude startup and upstream losses. Neither figure selects a fuse.
- **Boat USB service.** With power removed, isolate the logic feeds and open JP1. [Espressif](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) lists mutually exclusive power options. A disconnected jumper leaves GNSS, E22, nRF and I²C signals connected. Isolate those harnesses before USB-only service until powered-off behavior is established.
- **Remote USB service.** Isolate pack, J13, J14 and the complete H7/J1 connection before a single USB service source. Keep J5 on the display empty. Exclude a second USB source and any charger connection until power routing is reviewed. J1.1 empty alone cannot isolate the data pins.
- **Evidence still needed.** The [wiring check](module_power_review.py) finds 15 Boat and 13 Remote direct signal nets that cross supply domains. These are possible paths, not measured leakage. Check each partial-power state, input and rail sequencing, reverse current, voltage and ground drop at the farthest load, radio bursts, startup, fault shutdown and manual recovery under current-limited dummy loads before any assembly release. Include converter-failure overvoltage and source removal. Validate protection independently of firmware. No fault test on a live pack is implied.

## Copper and temperature

Both PCBs have four copper layers. The original trace-only ground routing has been supplemented with an In2 GND pour. Existing signal traces interrupt that layer, so it remains a partial ground reference. After the JP1 reroute, the filled areas are 4,763.3 mm² on Boat and 5,951.7 mm² on Remote, each with five outlines. KiCad reports no unconnected items or DRC violations. The pour uses solid connections for through-hole pads and thermal relief for SMD ground pads. Review solderability and the stackup with the assembler.

The [routing tool](power_routing.py) reserves the Boat 5 V branches, including the relocated JP1. It widens other clear supply tracks to 0.80 mm and clear Boat returns up to 2.00 mm. External connectors retain their positions. Remaining tracks include 0.50 mm runs and 0.25 mm fanouts, up to 1.75 mm per narrow segment. The ground paths are branched, and the reported total lengths are not series path lengths. Check the current carried by each shared segment, via, connector contact and return path before release.

## Shared-path estimate

The [shared-path review](shared_path_review.py) reads the actual track centerlines and assigns each assumed load to one lowest-resistance path. It sums the currents on shared edges. It assumes 35 µm copper at 60 °C, 1.6 mm board thickness, 0.4 mm via drills and 25 µm plating. It excludes the GND pour, parallel current sharing, contact resistance and module copper. It is a routing diagnostic with uncertain results, not a network solution or a guaranteed bound. The Boat DevKit return is assigned to one header pin. Actual module current distribution is unknown.

| Example | Before widening | Current routing |
| --- | ---: | ---: |
| Boat DevKit 5 V path, 0.750 A | 180.8 mV | 20.2 mV |
| Boat DevKit return path, 0.750 A | 86.0 mV | 38.2 mV |
| Remote nRF supply path, 0.250 A | 29.7 mV | 20.9 mV |
| Remote nRF return path, 0.250 A | 89.8 mV | 76.5 mV |

These are assigned trace-only drops under simultaneous planning loads. The GND pour can change return currents and drops substantially. The Boat main supply and Remote shared return deserve priority during measurement. Check connector and jumper drops, radio bursts, rail tolerance and actual source voltage at the load.

For illustration, a 100 mm one-way, 0.50 mm wide, 35 µm copper trace at 20 °C has about 0.0985 Ω resistance. An equally long and wide return doubles that to about 0.197 Ω. At 1 A the pair would drop about 0.197 V and dissipate about 0.197 W. A 0.25 mm trace has twice the resistance per unit length. These examples exclude vias, contacts and temperature rise. Actual copper thickness is unconfirmed. This calculation does not establish safe current or temperature rise.

Review return-path continuity and routing before fabrication. Consider a dedicated ground layer and wider shared supply paths, then rerun the routing and parity checks. Check heat sources and enclosure temperature at maximum realistic load, low battery, and the intended ambient range. Record input/output voltages, ripple, branch current, converter and connector temperatures, and the hottest accessible enclosure surface after thermal stabilization. Set acceptance limits from the exact component, battery and enclosure specifications. No temperatures have been measured.

### Boat J9 margin study

**Hold J9.** Moving JP1 beside J9 reduces the estimated DevKit pair drop from 155.0 to **58.4 mV** (62%) at the planning loads. The candidate latched breaker clears the trial target at the nominal source with reserve. Both protection options miss it at the low source. Run `shared_path_review.py` with KiCad Python to recalculate both cases on the checked-in PCB.

| Protection and copper | Switch allowance | PCB pair | J1.21 at 5.000 V | At 5.000 V with reserve | At 4.790 V with reserve |
|---|---:|---:|---:|---:|---:|
| TPS2553-1, present routing | 135.7 mV | 58.4 mV | 4.738 V | 4.673 V | 4.463 V |
| TPS259474L, present routing | 62.2 mV | 58.4 mV | 4.812 V | 4.769 V | 4.559 V |

The drop columns use the 1.005 A planning load, including 0.750 A on the DevKit branch. The reserve columns scale all currents by 1.25 for sensitivity only. Voltages reference J1.22. The 4.75 V comparison target is an illustrative 5% drop from nominal. It is **not** an Espressif input limit. The TPS2553-1 needs at least 5.077 V and the TPS259474L needs at least 4.981 V at the switch input for this target with reserve, before additional unmodeled losses. Do not raise the source voltage to compensate. Check every load's high and low limits first.

- **Breaker.** A separate [TPS259474L on the converter output](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=30) would replace the J9 TPS2553-1 in this study. At 2.10 kΩ ±1% on ILM, equation 5 and the ±10% accuracy above 1 A give 1.4147–1.7640 A. The low threshold clears the 1.25625 A budget by 158.5 mA versus 18.2 mA. The upper threshold increases. Recheck the weakest branch and converter under fault. The model uses [45 mΩ characterized at 3 A](https://www.ti.com/lit/ds/symlink/tps25947.pdf#page=9) plus a fixed 17 mV sensitivity allowance for ideal-diode regulation. The latter rounds up the 10 mA figure and is not a guaranteed bound at these loads. Confirm default-off control, OVLO thresholds and response, ramp, timer, fast trip, fault energy and recovery. The breaker can pass excess current before opening. Retain the upstream protection and coordinated shutdown.
- **Wiring.** All rows include 67.5 mV nominal for the harness and contacts. Assume 100 mm one way across both tails, [AWG 22 equivalent copper area 0.326 mm²](https://www.te.com/content/dam/te-com/documents/industrial/global/Intercontec_OCA_CH_EN_w.pdf#page=34), both conductors at 60 °C, 40 mΩ total loop allowance for J9 and the inline pair, and 20 mΩ for JP1 and the two DevKit socket contacts. These are trial values. Add any converter plug, adapter, additional protection or other series losses and verify actual lengths, crimps and contact resistances.
- **Routing.** J9.1 at (10, 72) now shares 7.75 mm of 2.00 mm rear copper with JP1.1 at (10, 64.25). JP1.2 at (7.46, 64.25) feeds J1.21 through 78.21 mm of 1.50–2.00 mm rear copper with no vias. The 38.2 mV return estimate is unchanged. The open-link check requires J3.1, J8.1 and TP2 to remain on J9 and the DevKit 5 V branch to be separate. It cannot detect backfeed through external signals. Verify shunt access beside the mated J9, contact ratings, regulator tolerance and loaded voltages before release.
- **Source.** Olimex specifies a nominal 5 V, 2 A output. Its actual regulation remains open. As an independent sensitivity case, the [TSR 2-2450](https://www.tracopower.com/sites/default/files/products/datasheets/tsr2_datasheet.pdf#page=2) from the master specification gives a static study range of 4.790–5.210 V by adding 2% setting, 0.5% line, 1% load and 0.02%/K over an assumed 35 K. Check the actual module, derating, startup capacitance, ripple, load steps, motor disturbances and foldback. The table excludes these dynamics.
- **DevKit.** The [Espressif v1.1 reference schematic](https://dl.espressif.com/dl/schematics/SCH_ESP32-S3-DevKitC-1_V1.1_20221130.pdf#page=2) shows an [SGM2212](https://www.sg-micro.com/product/SGM2212) rated for 800 mA output. The 937.5 mA reserved input is not usable as an assumed 3.3 V output allowance. Identify the fitted regulator and check its actual output load and heating. Verify converter output, J9, JP1, J1.21 relative to J1.22, 3.3 V, GNSS and E22 under startup, load changes and radio bursts before any release.

## Enclosure heat sensitivity

If all logic input power becomes heat inside the enclosure, the planning totals are 7.271 W for Boat and 5.118 W for Remote. This assumes the converters are inside. Charging, battery losses, sun exposure and other branches are excluded. The Boat enclosure geometry and material remain unverified.

The Remote SCAD bounding box is approximately 310 × 209 × 70 mm. A rectangular approximation has 0.202 m² surface area. The following sensitivity study uses an assumed active fraction of that area, 3.25 mm plastic walls with conductivity 0.2 W/(m·K), and hypothetical internal/external heat-transfer coefficients. It treats convection and wall conduction as series resistances. Actual geometry, radiation, grip contact and local hot spots can change the result substantially.

| Scenario | Active area | Internal / external coefficient W/(m²·K) | Resistance | Rise at 5.118 W |
| --- | ---: | ---: | ---: | ---: |
| Restricted | 25% | 2 / 5 | 14.17 K/W | 72.5 K |
| Middle | 50% | 5 / 8 | 3.37 K/W | 17.3 K |
| Favorable | 100% | 8 / 12 | 1.11 K/W | 5.7 K |

These are sensitivity cases, not predicted operating temperatures. The linear model becomes especially unreliable at large rises. At an assumed 30 °C ambient the middle case gives about 47 °C lumped internal temperature. It cannot establish battery, display, converter or touch-surface temperature.

Keep the converter zone away from the battery bay and radio antennas, preserve the display flex clearance, and assess a nonconductive path to the shell before changing vents or adding metal. The current CAD does not validate these heat paths. Measure the assembled enclosure at representative ambient temperatures, backlight levels and radio activity. Check battery and charging temperatures separately against the exact pack and charger limits.

## RF layout

The Boat PCB has a nominal antenna rule area at x=59.5–70.0 mm and y=7.6–26.4 mm. The audit checks its tracks, vias and pads on the carrier. The DevKit socket and antenna orientation remain subject to exact module confirmation. Espressif recommends at least 15 mm housing clearance around the PCB antenna in all directions. The current CAD does not establish that clearance in the enclosure.

Remote radio modules and the Waveshare board are connected by harnesses. Their antenna locations and keepouts are outside the carrier's geometry. The carrier has no designed RF feedline. Verify the exact module antenna connectors, coax bend and strain relief, separation from batteries and switching converters, and the final ground return arrangement. Check Wi-Fi and nRF coexistence at 2.4 GHz and test both radio links in the assembled enclosure. Verify regional radio settings and antenna gain before transmitting. RF performance remains unmeasured.

The [Remote placement preview](remote/placement_study.svg) shows candidate coax corridors as cyan dashed lines. Direct center-to-exit lines cross the joystick envelopes, so the proposed routes pass along their inner sides. With waypoints at (−72, 26) and (72, 26), the nRF and E22 paths span 99.9 mm and 106.3 mm in plan from module centers to antenna openings. The audit checks 2 mm padding against the nominal obstacles and shell. Do not order cable to these lengths. Actual connector locations, depth, bend radius, antenna spacing, coax loss and strain relief remain unverified. Run `python -B rf_layout_audit.py --remote-plan` to repeat the check.

## Verification

Run `python -B power_budget.py` for the calculation and `python -B power_budget.py --test` for its tests. Run `python -B rf_layout_audit.py` and `python -B shared_path_review.py` with KiCad Python to inspect the actual boards. Use `shared_path_review.py --thermal-only` for the thermal sensitivity study. Both audit scripts support `--test` for portable checks. The CI workflow runs the portable tests. KiCad ERC, DRC and parity checks remain documented in the [carrier README](README.md).

Sources for published references and design guidance include [Waveshare display specifications](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3), [Ebyte E22-900T22S specifications](https://www.ebyte.com/product/1587.html), [Olimex DCDC6-16-TO5](https://www.olimex.com/Products/Power-Supply/Modules/DCDC6-16-TO5/), [Pololu D24V10F3](https://www.pololu.com/product/2830/specs), and [Espressif PCB layout guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/pcb-layout-design.html).

The trace resistance calculation follows the [Polar Instruments resistance method](https://www.polarinstruments.com/support/cits/AP144.html). Copper thickness and via plating remain assumptions.

## Module power and contact review

The [module power review](module_power_review.py) assigns the assumed simultaneous loads to individual supply and return contacts. With the 25% planning reserve, Boat J9 carries 1.25625 A per supply and return contact. Boat JP1 and the assigned DevKit socket return each carry 0.9375 A. Their actual contact ratings are unverified. Remote J13.1 carries 1.19375 A, J14.1 and J14.2 each carry 0.6875 A, and the proposed J1.1 logic source carries 0.125 A. The allocation assigns each load to one return contact and assumes the logic share returns through J1.2 and J14.2. Signal currents and alternative return paths are excluded.

The following manufacturer series ratings are conditional reference values for genuine contacts with the indicated wire. They do not establish the rating of a purchased harness, PCB, jumper or clone. Verify the exact mating housings, contact part numbers, crimp tooling, wire gauge, ambient temperature and populated circuits.

| JST series | Reference current | Reference wire | Source |
| --- | ---: | --- | --- |
| VH | 10 A | AWG 16 | [JST VH](https://www.jst.com/wp-content/uploads/2021/08/eVH-new.pdf) |
| XH | 3 A | AWG 22 | [JST XH](https://www.jst.com/wp-content/uploads/2025/06/eXH.pdf) |
| PH | 2 A | AWG 24 | [JST PH](https://www.jst.com/products/crimp-style-connectors-wire-to-board-type/ph-connector/) |
| ZH | 1 A | AWG 26 | [JST ZH](https://www.jst.com/products/crimp-style-connectors-wire-to-board-type/zh-connector/) |

The [proposed wire sizes](README.md#candidate-crimp-contacts) differ from these reference gauges on VH, XH and PH. The report leaves those combinations unrated. Only ZH matches its reference gauge. Check the actual wire, terminal, bundling and temperature before assigning current capacity. The DevKit socket and JP1 also require part-specific ratings. The Waveshare H7 cable needs a verified adapter to the carrier's XH J1. Check pin order and mating geometry against the [Waveshare schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf) and [FAQ](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/FAQ). The modeled J1.1 load is a future scenario. That cavity stays empty for now. Prevent backfeed via SDA/SCL while the logic supply is absent.

### Remote logic supply hold

**Keep the entire Remote J1 plug disconnected.** H8 sets H7 VCC and the external SDA/SCL pull-up voltage in the [standard Waveshare schematic, sheet 1](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Sch.pdf#page=1). Even with J1.1 empty, a 5 V selection could raise the data and clock lines above the intended 3.3 V domain. Verify the exact board, H8 at 3.3 V, polarity and startup/shutdown behavior before connection.

The reference board lists an 800 mA regulator. Its total rating does not establish available external current. The planning gate requires at least 125 mA of verified spare 3.3 V capacity after onboard loads, plus verified sequencing and backfeed behavior. Check the I²C voltage domains and pull-ups as well. If capacity is insufficient, review a separate regulated supply and an isolated J1.1 connection. Never join regulator outputs.

J14 must feed a verified 5 V input on the Waveshare board through an appropriate adapter. Do not connect 5 V to the single-cell battery connector. The 1S4P pack, charger and converters remain external and unselected. Confirm input protection, charging behavior and low-battery operation against the actual parts.

### Shared I2C lines

The [calculation](module_power_review.py) models the two Remote lines separately at nominal 3.3 V. These scenarios guide component selection. They do not establish the actual bus speed or capacitance.

- On the Waveshare reference, M1 separates the host and H7 segments. R99–R102 give one 4.7 kΩ pull-up per line per side. The estimate counts both sides when driven LOW and models only the external segment during rise.
- The [candidate Adafruit layouts](README.md#adapter-endpoint-evidence) add one 10 kΩ pull-up per line on each of J6, J7 and J8. The ADC's JP2.5 to JP2.4 strap also connects a 10 kΩ branch of R1 from SDA to ground. That reduces SDA's final HIGH voltage and slows its rise through the logic thresholds.
- The model assumes both [SC18IS606-EVB JP4 links](https://www.nxp.com/docs/en/user-manual/UM11666.pdf#page=5) removed, no J11 bus pull-ups and carrier R7/R8 empty. The fitted EVB jumper state and bridge revisions remain unknown. The two extra loads below are sensitivity examples, not JP4 values.

| External pull-ups per line | Parallel pull-up | LOW load at 0.4 V | SDA HIGH | SCL / SDA maximum local pF at 400 kHz |
| --- | ---: | ---: | ---: | ---: |
| H7 and J6–J8 only | 1950 Ω | 2.104 mA | 2.761 V | 181.6 / 134.5 |
| Add one 4.7 kΩ per line | 1378 Ω | 2.721 mA | 2.900 V | 256.9 / 210.9 |
| Add one 2.2 kΩ per line instead | 1034 Ω | **3.422 mA** | 2.991 V | 342.5 / 297.0 |

Using [TI SLVA689A, section 2](https://www.ti.com/lit/an/slva689/slva689.pdf#page=3), the screening limits are 3 mA at 0.4 V and 1000/300 ns rise for Standard/Fast mode, capped at 400 pF. The LOW estimate conservatively ignores the pull-down's assistance. The local rise uses the divider's Thévenin resistance and the time from 30% to 70% of supply. All three 100 kHz estimates reach the 400 pF cap. The 2.2 kΩ scenario exceeds the current reference at either rate.

Verify the weakest device's actual thresholds and sink limit, component tolerances, shifter behavior, other populated loads, wiring capacitance and the ADC hold time. Check both sides of M1 under load. Keep R7/R8 empty. On Boat, inventory the DevKit, J3 compass, J4 GY-91, J5 INA231 and J6 MCP pull-ups and their rails before choosing R3/R4. Leave those positions empty too. Do not infer compass logic voltage from J3's 5 V supply.

### Boat supply and USB

J9, J10 and J11 use separate regulated inputs. JP1 carries the DevKit's assumed 0.750 A load. Open JP1 before connecting USB to the DevKit and verify the full power sequence against the [Espressif guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html). JP1 only opens the 5 V link. Radio, GNSS and I/O paths can still backfeed. Check those paths before powering either source. Confirm the exact socket and jumper ratings and converter protection.

### Boat sensor feeds and I2C

The [Boat sensor port](../../../Boat/source/tracker_sensor_port.cpp) requests 100 kHz after its pin gate. The [carrier model](carrier_model.py) connects SCL to J1.7 (GPIO7) and SDA to J1.12 (GPIO8). The four adapters share both lines, with no isolation on the carrier. The table uses 7-bit addresses. The load allowances come from [the path model](shared_path_review.py) and include no measured current data.

| Feed | Supply | Assumed mA / with reserve | Address and checks before connection |
| --- | --- | ---: | --- |
| J1.21 DevKit | 5V_MAIN via JP1 | 750 / 937.5 | Controller. Confirm the [exact socket revision](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html), pull-up settings and powered-off pin behavior. J1.1 and J1.2 stay unconnected. |
| J3.1 M100 PRO | 5V_MAIN | 100 / 125 | [HGLRC](https://www.hglrc.com/products/hglrc-m100-pro-gps) lists 3.6–5.5 V input and a [QMC5883L](https://www.qstcorp.com/upload/pdf/202512/13-52-04%20QMC5883L%20Datasheet%20Rev.%20B.pdf) at default 0x0D. Verify the compass variant, UART levels and I²C pulls before attaching any signal to the DevKit. |
| J4.1 GY-91 | 3V3_SENSOR to VIN | 60 / 75 | [Ardboard](https://www.ardboard.com/index.php?product_id=512&route=product/product) lists 3–5 V input and 3V3 as an output. Verify regulator dropout and logic levels. [MPU-9250](https://invensense.tdk.com/wp-content/uploads/2015/02/PS-MPU-9250A-01-v1.1.pdf) targets 0x68 with AD0 low. The sensor port accesses the AK8963 at 0x0C after bypass and probes the [BMP280](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf#page=28) at 0x76 then 0x77. |
| J5.1 Ardboard 1491 | 3V3_SENSOR | 20 / 25 | [INA231](https://www.ti.com/lit/ds/symlink/ina231.pdf#page=20) supports 2.7–5.5 V VS. A1 and A0 low select 0x40. Confirm module straps and pulls. J5 carries logic only. Leave the separate [BUS sense lead](../../../Boat/docs/BOAT_R27_INA231_SELECTED_VOLTAGE_ONLY.md) disconnected and keep traction current off the shunt. |
| J6.1 Waveshare 15391 | 3V3_SENSOR | 20 / 25 | [MCP23017](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23017-Data-Sheet-DS20001952.pdf) uses 0x27 with A2–A0 high. On the [published board schematic](https://www.waveshare.com/w/upload/5/54/MCP23017-IO-Expansion-Board-Schematic.pdf), R5–R7 pull them high with JP1–JP3 open. Verify the actual jumpers and leave interrupts unused. |

The J4–J6 allowances total 100 mA, or 125 mA with reserve. J3 draws from the separate 5 V budget. The [Waveshare listing](https://www.waveshare.com/mcp23017-io-expansion-board.htm) mentions a voltage translator, but the schematic shows a direct bus and a 10 kΩ pull-up to VCC on each line (module R3/R4). Treat the board as direct 3.3 V until its revision is known. Keep **carrier R3/R4 empty**.

Run `python -B module_power_review.py` to reproduce these nominal cases at 3.3 V. Each case assumes the same pull-ups on both lines, with zero contribution from unlisted boards. That simplification applies only to the examples. The [calculation](module_power_review.py) requires a separate complete inventory per line for an actual design review.

| Per-line scenario | Parallel resistance | Load at 0.4 V | 100 / 400 kHz RC ceiling |
| --- | ---: | ---: | ---: |
| Only the J6 schematic pull-up | 10,000 Ω | 0.290 mA | 118.0 / 35.4 pF |
| J6 plus hypothetical 4.7 kΩ each on J4 and J5 | 1,903 Ω | 1.524 mA | 400.0 / 186.1 pF |
| J6 plus hypothetical 2.2 kΩ each on J3–J5 | 683 Ω | **4.245 mA** | 400.0 / 400.0 pF |

The [TI rise-time calculation](https://www.ti.com/lit/an/slva689/slva689.pdf#page=3) caps both columns at 400 pF. The strongest case exceeds the 3 mA reference even at 100 kHz. The [INA231 input LOW limit](https://www.ti.com/lit/ds/symlink/ina231.pdf#page=5) is 0.4 V. The [MCP23017 SDA output specifications](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23017-Data-Sheet-DS20001952.pdf#page=4) do not guarantee that level at 3.3 V for the assembled load. Check each driver against all receivers, including ground offsets. Verify actual resistor values, voltages, line capacitance, rise times and backfeed with either rail off. No pull-up selection or hardware acceptance follows from the scenarios.

### Nominal Remote heat clearances

The tagged SCAD blocks are visual placeholders. The calculations use their front-view rectangles and the candidate 100 × 75 mm carrier at (0, +3) mm. They give minimum planar distances only.

| Pair | Nominal planar gap |
| --- | ---: |
| Carrier to battery | 5.5 mm |
| Carrier to charge/protection block | 29.7 mm |
| Carrier to converter block | 9.2 mm |
| Carrier to distribution block | 10.1 mm |
| Battery to charge/protection block | 11.5 mm |
| Battery to converter block | 11.5 mm |
| Battery to distribution block | 11.5 mm |

The rotated 24 × 38 mm converter at (65.5, −62) clears the lower keys in plan. The distribution and charge blocks are at (−68.5, −50) and (−68.5, −74). The assumed one-piece battery occupies 84 × 42 × 42 mm at Z = 7–49 mm on the [removable tray](../../../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly). Its mounting ears leave only 2.5 mm to the adjacent blocks. The USB opening starts at Z = 52.25 mm, giving 3.25 mm of nominal vertical separation above the pack. Check plug overhang, cable bends, protection board, restraint, wiring and actual part heights. These envelope checks cannot establish airflow, insulation, hot spots or cell temperature.

Run `python -B module_power_review.py` for the screening report and `python -B module_power_review.py --test` for the portable tests. The default logic-source state remains unknown.
