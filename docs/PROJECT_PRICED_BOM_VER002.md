# Flytec V080 — priced procurement BOM (VER002)

**Snapshot:** 2026-12-08 (focused sonar candidate refresh) | **Development branch:** `platformio-unified-r30h20` | **Currency:** EUR gross planning values unless noted. Official firmware versions remain Boat VER014 / Remote VER028.

The current [logic-carrier BOM](PCB_DESIGN/logic_carriers/BOM.csv) and [harness schedule](PCB_DESIGN/logic_carriers/HARNESS.csv) cover the Boat and Remote drafts. Carrier contacts and wire sizes are candidates and have no new price quote. R09 still requires a confirmed breakout. R10's historical quantity includes a second ADC, while the current Remote carrier connects one joystick ADC. The [older combined carrier list](PCB_DESIGN/CARRIER_ASSEMBLY_BOM_CANDIDATES_R1.csv) and Open Echo quote remain historical. Sonar development is frozen. The snapshot totals below are unchanged.

The nine [proposed service connections](PCB_DESIGN/logic_carriers/README.md#inline-service-pairs) add 18 housings and 68 contacts to the harness plan. The [Remote mounting parts](../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_CONCEPT_AND_FIT_REVIEW_R6_4.md#prototype-parts-and-assembly), pads, straps, fasteners, [external protection and USB-C adapter](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#external-protection-and-wiring) also need separate quotes after verification. None of these additions is priced in this snapshot. The [standalone display supply option](PCB_DESIGN/logic_carriers/POWER_THERMAL_RF_REVIEW.md#standalone-remote-usb-c-source) would omit J14, omit the J13.2 feed and require a new J1 adapter. Do not combine quantities across the two options. The updated [Remote mount](../Remote/New_Handheld_Remote/MECHANICAL/REMOTE_INTERNAL_LAYOUT_R6_3.md) adds four identical angled printed bridges and four candidate M2.5 fasteners. The [E22 draft](PCB_DESIGN/logic_carriers/README.md#e22-900t22s-pad-decision) leaves module pad 3 isolated. Verify the purchased breakout before ordering harnesses. The new USB-C study requires two TPS61088 converters, a TUSB321AI controller, four TPS259474L protection stages and external supervision. These replace parts of the earlier option and remain unpriced. The Boat JP1 move changes no part quantities.

## Summary

| Scope | Rows | Price status | Provisional subtotal |
|---|---:|---|---:|
| Boat + Remote base register | 52 | Existing priced/candidate/budget rows | **€736.18** |
| Optional sonar hardware O05 + O06 | 2 | Both unavailable at time checked | **€104.04** |
| Optional analog water-temperature interface O07 | 1 | Unpriced; interface unidentified | **TBD** |
| Full register | 59 | Includes optional, owned, TBD and out-of-scope rows | Base remains **€736.18** |

The sonar option estimate combines the Open Echo TUSS4470 shield (€71.19 estimated from US$78) and wired Lucky 718LIC D+T transducer (€32.85 estimated from US$35.99). Elecrow listed the shield as out of stock; the Lucky official store listed the transducer as backordered. The USD conversions use the latest available ECB reference rate checked for this snapshot, 1 EUR = 1.0957 USD on 2026-11-27. Shipping, import charges and final Bulgarian VAT treatment are not included. Do not treat €104.04 as an available checkout price.

**Hardware selection update (2026-12-01):** the Open Echo board option O05 is superseded and should not be purchased for the current design. The current proposal is a custom integrated ESP32/TUSS4470 shield based on TI reference circuitry; its PCB, assembly, and parts remain unpriced/TBD. The 2026-11-30 O05 amount above is retained only as a historical quote, not the current sonar hardware budget.

**Sonar component price refresh (2026-12-08):** DigiKey's German product pages returned one TUSS4470 at EUR 4.23 ex VAT (3,366 shown in stock) and one TPS7B6933QDBVRQ1 at EUR 1.26 ex VAT (2,622 shown in stock). The page captures are marked as crawled about three weeks ago and last month respectively, so these are the latest retrieved listing values, not verified live checkout quotes. Applying 20% Bulgarian VAT gives planning figures EUR 5.08 and EUR 1.51, or EUR 6.59 combined before shipping. Inventory and totals can change; confirm at checkout. This excludes passives, power switch, PCB/assembly, connectors and the unverified probe. Source URLs and the checked-date caveat are in [`CARRIER_ASSEMBLY_BOM_CANDIDATES_R1.csv`](PCB_DESIGN/CARRIER_ASSEMBLY_BOM_CANDIDATES_R1.csv).

The sonar ESP32 DevKitC V4 with 4 MB flash is already owned by the user, so it adds **€0 new purchase cost**. A current replacement listing is not needed for this build. The existing €736.18 base subtotal and its previous assumptions were not re-quoted in this focused sonar price refresh; use the older register’s dated vendor entries as historical planning figures, not fresh quotes.

## Register

[**Full 59-row register, including the dated sonar quote and the unpriced analog temperature interface**](procurement/Flytec_V080_Full_BOM_Prices_2026-11-30.csv).

The previous snapshot is retained at [VER001 summary](archive/revisions/PROJECT_PRICED_BOM_VER001.md) and [2026-11-23 register](archive/revisions/procurement/Flytec_V080_Full_BOM_Prices_2026-11-23.csv).

## Temperature sensor status

The manufacturer describes the wired 718LIC D+T as a 200 kHz, 45-degree transducer and advertises water temperature, but the public listing does not specify whether the temperature element is a thermistor, transistor junction, or another sensor. No conductor map, transistor part number, bias circuit, ADC voltage range, transfer function, or calibration curve is available. The requested analog temperature path is therefore recorded as O07/TBD and remains disabled. Do not connect an unknown probe conductor directly to the ESP32 ADC.

The software already transports normalized water-temperature values in centi-degrees C from Sonar through Boat to Remote. Once the sensor and its electrical interface are identified, implement only the corresponding calibrated ADC conversion and publish through that existing path. Keep raw sensor volts and calibration metadata available in the diagnostics during commissioning.

## Scope and pricing rules

- This refresh prices only the two currently identified sonar candidates. It does not claim that the complete 56-row historical base has been re-quoted.
- The ESP32 sonar board is user-owned. No replacement unit was added to the subtotal.
- `OPTION`, `BACKORDERED`, `OUT OF STOCK` and `TBD` are not procurement approvals.
- The earlier owner decision excluding dedicated independent hardware-failsafe equipment and its dedicated acceptance program remains in effect.
- Boat VER014 and Remote VER028 remain frozen. No release version was changed by this BOM update.

## Auxiliary light driver candidate — price checked 2026-12-07 (not included in historical subtotal)

Farnell Bulgaria currently lists one DFRobot DFR0457 MOSFET power controller (order code 2946078) at **€3.36 excluding VAT**, with 205 units shown in stock when checked. [Supplier listing](https://bg.farnell.com/dfrobot/dfr0457/mosfet-power-controller/dp/2946078) · [Manufacturer documentation](https://wiki.dfrobot.com/dfr0457/). This is a **single switched output channel**. Candidate use is one grouped lighting circuit for two compatible voltage-rated lamps switched together; it does not provide independent left/right channels. Two independent outputs using two DFR0457 modules would be €6.72 excluding VAT at this check, before shipping and any taxes. Bare LEDs additionally need individually sized current limiters; lamp supply, fuse, wiring and exact parts TBD. If two independent outputs are required, add a distinct GPIO and a protocol/UI decision as well. Price and stock are time-sensitive. No approval to purchase or energize; no change to frozen totals.
