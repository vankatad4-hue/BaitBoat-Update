"""Logical module harnesses and provisional footprints for the two logic carriers.

Connector pin numbers describe our PCB headers. They are NOT manufacturer module
pin numbers. An adapter harness must be checked against each purchased module.
No sonar or actuator power/output connections are included.
"""
from dataclasses import dataclass


@dataclass(frozen=True)
class Part:
    ref: str
    value: str
    footprint: str
    nets: tuple
    x: float
    y: float
    angle: float = 0
    kind: str = "connector"
    dnp: bool = False


def header(ref, value, nets, x, y, family="XH", angle=0):
    """Define a keyed through-hole header and its carrier-side pin order."""
    n = len(nets)
    if family == "XH":
        fp = f"Connector_JST:JST_XH_B{n}B-XH-A_1x{n:02d}_P2.50mm_Vertical"
    elif family == "VH":
        fp = f"Connector_JST:JST_VH_B{n}P-VH_1x{n:02d}_P3.96mm_Vertical"
    elif family == "PH":
        fp = f"Connector_JST:JST_PH_B{n}B-PH-K_1x{n:02d}_P2.00mm_Vertical"
    elif family == "ZH":
        fp = f"Connector_JST:JST_ZH_B{n}B-ZR_1x{n:02d}_P1.50mm_Vertical"
    else:
        raise ValueError(family)
    return Part(ref, value, fp, tuple(nets), x, y, angle)


def socket(ref, value, nets, x, y):
    """Place one 22-position DevKit socket row along the reference outline."""
    return Part(ref, value,
                "Connector_PinSocket_2.54mm:PinSocket_1x22_P2.54mm_Vertical",
                tuple(nets), x, y, -90)


def resistor(ref, value, a, b, x, y, dnp=False):
    """Use a hand-assemblable 0805 resistor footprint."""
    return Part(ref, value, "Resistor_SMD:R_0805_2012Metric", (a, b), x, y,
                kind="R", dnp=dnp)


def capacitor(ref, value, a, b, x, y, footprint="Capacitor_SMD:C_0805_2012Metric"):
    """Define a two-terminal bypass or filter capacitor."""
    return Part(ref, value, footprint, (a, b), x, y, kind="C")


def testpoint(ref, net, x, y):
    """Define an accessible plated test pad for a named low-voltage net."""
    return Part(ref, net, "TestPoint:TestPoint_THTPad_D1.5mm_Drill0.7mm", (net,), x, y)


def mounting_holes(name, size):
    """Return provisional M3 centers, keeping the Boat screw head clear of the DevKit."""
    w, h = size
    upper_left = (3.5, 33.0) if name.startswith("Boat_") else (3.5, 3.5)
    return (upper_left, (w-3.5, 3.5), (3.5, h-3.5), (w-3.5, h-3.5))


def boat():
    """Boat module carrier, with all sonar and actuator pins left open."""
    row1 = [None, None, "DEVKIT_EN", "GNSS_TX", "GNSS_RX", "E22_NRST", "I2C_SCL",
            "E22_M0", "E22_M1", "E22_TX", "E22_RX", "I2C_SDA", None, None,
            "NRF_CSN", "NRF_CE", "NRF_MOSI", "NRF_SCK", "NRF_MISO", "E22_AUX",
            "DEVKIT_5V", "GND"]
    row3 = ["GND"] + [None] * 19 + ["GND", "GND"]
    parts = [
        socket("J1", "S3 DevKit J1", row1, 66.47, 5.57),
        socket("J2", "S3 DevKit J3", row3, 66.47, 28.43),
        header("J3", "M100 PRO adapter", ["5V_MAIN", "GND", "GNSS_TX", "GNSS_RX", "I2C_SCL", "I2C_SDA"], 4, 41.5, "VH"),
        header("J4", "GY-91 adapter", ["3V3_SENSOR", "GND", "I2C_SCL", "I2C_SDA"], 33, 39),
        header("J5", "INA231 adapter", ["3V3_SENSOR", "GND", "I2C_SCL", "I2C_SDA"], 48, 39),
        header("J6", "MCP23017 adapter", ["3V3_SENSOR", "GND", "I2C_SCL", "I2C_SDA"], 62, 39),
        header("J7", "nRF adapter", ["3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE"], 4, 52, "VH"),
        header("J8", "E22 adapter", ["5V_MAIN", "GND", "E22_TX", "E22_RX", "E22_NRST", "E22_AUX", "E22_M0", "E22_M1"], 34, 52, "VH"),
        header("J9", "5V input", ["5V_MAIN", "GND"], 10, 72, "VH"),
        header("J10", "RF input", ["3V3_RF", "GND"], 24, 72, "XH"),
        header("J11", "Sensor input", ["3V3_SENSOR", "GND"], 44, 72, "PH"),
        Part("JP1", "5V USB isolation link", "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical",
             ("5V_MAIN", "DEVKIT_5V"), 10, 64.25, -90),
        resistor("R1", "47k", "NRF_CE", "GND", 13, 61),
        resistor("R2", "10k", "NRF_CSN", "3V3_RF", 20, 61),
        capacitor("C1", "100n 16V", "3V3_RF", "GND", 5, 61),
        capacitor("C2", "10u 10V", "3V3_RF", "GND", 32, 63,
                  "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm"),
        resistor("R3", "4k7 DNP", "I2C_SCL", "3V3_SENSOR", 53, 61, True),
        resistor("R4", "4k7 DNP", "I2C_SDA", "3V3_SENSOR", 63, 61, True),
    ]
    for i, (net, x, y) in enumerate((
        ("GND", 73, 65), ("5V_MAIN", 17, 66), ("3V3_RF", 37, 66),
        ("3V3_SENSOR", 58, 69), ("I2C_SDA", 68, 61), ("I2C_SCL", 73, 61),
        ("E22_TX", 66, 56), ("E22_RX", 75, 58), ("DEVKIT_EN", 74, 44),
    ), 1):
        parts.append(testpoint(f"TP{i}", net, x, y))
    return "Boat_Logic_Carrier", (77, 79), parts, [(59.5, 7.6, 70, 26.4)]


def remote():
    """Remote module carrier with external bridge and expander adapters."""
    parts = [
        header("J1", "Waveshare I2C adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL"], 10, 9),
        header("J2", "Left joystick", ["3V3_LOGIC", "GND", "JOY_LX", "JOY_LY"], 23, 8, "PH"),
        header("J3", "Right joystick", ["3V3_LOGIC", "GND", "JOY_RX", "JOY_RY"], 40, 8, "ZH"),
        header("J4", "Left keys", ["GND", "KEY_MENU", "KEY_CAL", "KEY_HOME", "KEY_STOP"], 60, 8),
        header("J5", "Right keys", ["GND", "KEY_HL", "KEY_HR", "KEY_KL", "KEY_KR", "KEY_LIGHT", "KEY_SPEED", "KEY_BACK", "KEY_OK"], 5, 22),
        header("J6", "MCP 0x20 adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "KEY_MENU", "KEY_CAL", "KEY_HOME", "KEY_STOP", "KEY_HL", "KEY_HR", "KEY_KL", "KEY_KR", "KEY_LIGHT", "KEY_SPEED", "KEY_BACK"], 34, 22),
        header("J7", "MCP 0x21 adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "NRF_CE", "KEY_OK"], 5, 37),
        header("J8", "ADS1115 adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "ADC_LX", "ADC_LY", "ADC_RX", "ADC_RY"], 29, 37),
        header("J9", "nRF adapter", ["3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE"], 56, 37, "VH"),
        header("J10", "SC18IS606 adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN"], 5, 51, "PH"),
        header("J11", "SC16IS750 adapter", ["3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "E22_RX", "E22_TX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST"], 29, 51),
        header("J12", "E22 adapter", ["5V_E22", "GND", "E22_TX", "E22_RX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST"], 67, 51, "VH"),
        header("J13", "Power module input", ["GND", "SYS_5V", "3V3_RF", "5V_E22"], 8, 63, "VH"),
        header("J14", "Waveshare power adapter", ["SYS_5V", "GND"], 28, 63, "VH"),
    ]
    for i, axis in enumerate(("LX", "LY", "RX", "RY")):
        x = 40 + (i % 2) * 12
        y = 61 + (i // 2) * 8
        parts.append(resistor(f"R{i+1}", "1k", f"JOY_{axis}", f"ADC_{axis}", x, y))
        parts.append(capacitor(f"C{i+1}", "100n 16V", f"ADC_{axis}", "GND", x + 5, y))
    parts.extend([
        resistor("R5", "47k", "NRF_CE", "GND", 66, 61),
        resistor("R6", "10k", "NRF_CSN", "3V3_RF", 66, 65),
        capacitor("C5", "100n 16V", "3V3_RF", "GND", 71, 61),
        capacitor("C6", "10u 10V", "3V3_RF", "GND", 76, 65,
                  "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm"),
        resistor("R7", "4k7 DNP", "I2C_SCL", "3V3_LOGIC", 84, 70, True),
        resistor("R8", "4k7 DNP", "I2C_SDA", "3V3_LOGIC", 91, 68, True),
    ])
    for i, (net, x, y) in enumerate((
        ("GND", 94, 8), ("SYS_5V", 85, 22), ("3V3_LOGIC", 94, 22),
        ("3V3_RF", 86, 36), ("5V_E22", 94, 36), ("I2C_SDA", 22, 43),
        ("I2C_SCL", 58, 46), ("E22_TX", 60, 54), ("E22_RX", 60, 60),
    ), 1):
        parts.append(testpoint(f"TP{i}", net, x, y))
    return "Remote_Logic_Carrier", (100, 75), parts, []
