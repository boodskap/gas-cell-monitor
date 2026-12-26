"""Small board of one cell cartridge: remembers the cell, and keeps it at rest while nothing is plugged in.
x runs along the plug, y up. The plug's mouth is at the lower edge."""
import re, uuid
import boardkit
from boardkit import Board, run
write = boardkit.write_schematic
def write_schematic(b, folder):
    """3V3 comes in through the plug: a flag tells KiCad's check that it is fed. The flag is a copy of the one on GND."""
    write(b, folder); path = folder / f"{b.name}.kicad_sch"; s = path.read_text()
    def copy(lib_id, ref, x, y):
        i = s.index(f'(symbol (lib_id "{lib_id}") (at '); depth = 0
        for j in range(i, len(s)):
            depth += (s[j] == "(") - (s[j] == ")")
            if depth == 0: break
        part = s[i:j + 1]; ox, oy = map(float, re.match(r'.*?\(at ([-\d.]+) ([-\d.]+)', part).groups())
        part = re.sub(r"\(at ([-\d.]+) ([-\d.]+)", lambda m: f"(at {float(m[1]) - ox + x:.2f} {float(m[2]) - oy + y:.2f}", part)
        part = re.sub(r'#(FLG|PWR)\d+', ref, part)
        return re.sub(r'\(uuid "[^"]*"\)', f'(uuid "{uuid.uuid5(uuid.NAMESPACE_URL, b.name + ref)}")', part, count=1)
    m = re.search(r'\(symbol \(lib_id "power:PWR_FLAG"\) \(at ([\d.]+) ([\d.]+)', s); x, y = float(m[1]) - 7.62, float(m[2])
    new = copy("power:PWR_FLAG", "#FLG02", x, y) + "\n" + copy("power:+3V3", "#PWR099", x, y)
    path.write_text(s.replace("\n(sheet_instances", "\n" + new + "\n(sheet_instances", 1))
boardkit.write_schematic = write_schematic
b = Board("gas_cell_cartridge", "Gas cell cartridge board", date="2026-12-26",
          outline=[(-11.4, -9.7), (11.4, -9.7), (11.4, 9.7), (-11.4, 9.7)], radius=0.4,
          texts=[("Cell:", -7.0, 5.2, {"back": True}), ("W", -9.54, 3.4, {"back": True}), ("R", -7.0, 3.4, {"back": True}), ("C", -4.46, 3.4, {"back": True})],
          notes=["One of these goes with every cell. The memory keeps the gas, the cell's sensitivity and its zero.",
                 "Q1 joins W and R while the monitor is off or the cartridge is unplugged, as makers ask for zero-bias toxic cells.",
                 "Ammonia, hydrogen sulfide or chlorine: leave R3 off. Oxygen: fit R3 (0 ohm), leave Q1 off, R wire free.",
                 "Uncertified. It must not replace a certified gas detector."])
M = "Plug to the monitor"
b.add("J1", "Connector_Generic:Conn_01x07", "Connector_JST:JST_XH_S7B-XH-A_1x07_P2.50mm_Horizontal", "MONITOR",
      {1: "CELL_W", 2: "GND", 3: "CELL_R", 4: "CELL_C", 5: "+3V3", 6: "SCL", 7: "SDA"}, (-7.5, -0.3), 0, "S7B-XH-A", "JST XH socket, 7 pins, lying", M)
C = "Cell"
b.wires("J2", 3, "CELL", {1: "CELL_W", 2: "CELL_R", 3: "CELL_C"}, (-7.0, 7.85), 90, None, C)
b.add("Q1", "Device:Q_PJFET_DSG", "Package_TO_SOT_SMD:SOT-23", "MMBFJ177", {1: "CELL_W", 2: "CELL_R", 3: "GATE"}, (-8.7, 4.5), 0, "MMBFJ177", "P-channel JFET, SOT-23, pins 1 D, 2 S, 3 G. Leave off for oxygen", C)
b.res("R1", "10k", {1: "+3V3", 2: "GATE"}, (-4.4, 4.2), 0, block=C)
b.res("R2", "1M", {1: "GATE", 2: "GND"}, (1.0, 4.4), 0, block=C)
b.add("R3", "Device:R", "Resistor_SMD:R_0805_2012Metric", "0 (oxygen only)", {1: "CELL_R", 2: "CELL_C"}, (1.6, 8.0), 0, "0 ohm 0805", "Only for an oxygen cell", C)
E_ = "Memory"
b.add("U1", "Memory_EEPROM:24AA02-OT", "Package_TO_SOT_SMD:SOT-23-5", "24LC02B", {1: "SCL", 2: "GND", 3: "SDA", 4: "+3V3", 5: "GND"}, (5.4, 5.0), 0, "24LC02BT-I/OT", "Memory of 256 bytes, SOT-23-5", E_)
b.cap("C1", "100nF", {1: "+3V3", 2: "GND"}, (9.6, 5.0), 90, block=E_)
run(b)
