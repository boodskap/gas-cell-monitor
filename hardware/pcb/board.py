"""Gas cell monitor board for its own case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("gas_cell_monitor", "Gas cell monitor board", date="2026-12-26",
          outline=[(-32.4, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (0.0, 41.7), (0.0, 50.9), (12.0, 50.9), (12.0, 41.7), (32.4, 41.7), (32.4, 48.3),
                   (38.9, 48.3), (38.9, 100.0), (32.4, 100.0), (32.4, 106.2), (0.0, 106.2), (0.0, 56.5), (-9.6, 56.5), (-9.6, 59.6), (-32.4, 59.6)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (36.0, 86.0, 2.2), (3.2, 94.0, 2.2)],
          notes=["Uncertified. It must not replace a certified gas detector.",
                 "Pins as in gas_cell_monitor.ino: D0 buzzer (LOW = on) and button, D6 clock and D7 data of the converter and the cartridge.",
                 "D0 must not reach the radio board: U2 pin 1 stays open.",
                 "The amplifier is the one of the wiring diagram, with two single MCP6041 in place of one double MCP6042."])
b.core(xiao=(11.1, 61.8), wio=(29.7, 61.8), rot=0, d0="SOUND", d6="SCL", d7="SDA")
b.battery(plug=(-29.2, 48.0), fet=(26.4, 69.0), res=(31.2, 69.0))
b.radio_caps(c10u=(26.4, 65.2), c100n=(31.2, 65.2))
B = "Buzzer"
b.pnp_switch(2, "SOUND", "BUZZ+", q=(-4.2, 53.6), rb=(9.0, 55.8), rp=(13.6, 55.8), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-18.3, 52.0), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (-14.0, 44.2), 0, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
B = "Test button"
b.jst("J2", "XH", 2, "BUTTON", {1: "SOUND", 2: "GND"}, (-29.0, 55.6), 0, None, B)
B = "Cell cartridge"
b.jst("J3", "XH", 7, "CARTRIDGE", {1: "CELL_W", 2: "GND", 3: "CELL_R", 4: "CELL_C", 5: "+3V3", 6: "SCL", 7: "SDA"}, (13.4, 78.0), 0,
      {1: "W", 3: "R", 4: "C", 5: "3V", 6: "CK", 7: "DA"}, B)
B = "Steady voltage: 0.93 V"
b.res("R6", "1M", {1: "+3V3", 2: "VREF"}, (4.6, 104.2), 0, block=B)
b.res("R7", "390k", {1: "VREF", 2: "GND"}, (4.6, 101.6), 0, block=B)
b.cap("C3", "100nF", {1: "VREF", 2: "GND"}, (4.6, 99.0), 0, block=B)
B = "Holds the cell's reference pin steady"
b.res("R8", "10k", {1: "VREF", 2: "HOLD_P"}, (8.2, 90.8), 0, block=B)
b.res("R9", "10M", {1: "HOLD_P", 2: "SDA"}, (8.2, 88.0), 0, block=B)
b.add("U3", "Amplifier_Operational:MCP6001-OT", "Package_TO_SOT_SMD:SOT-23-5", "MCP6041", {1: "HOLD_OUT", 2: "GND", 3: "HOLD_P", 4: "HOLD_N", 5: "+3V3"}, (14.2, 94.4), 0, "MCP6041T-I/OT", "Nanopower operational amplifier, SOT-23-5", B)
b.cap("C6", "100nF", {1: "+3V3", 2: "GND"}, (14.2, 98.2), 180, block=B)
b.cap("C4", "100nF", {1: "HOLD_OUT", 2: "HOLD_N"}, (14.2, 91.0), 0, block=B)
b.res("R10", "10k", {1: "CELL_R", 2: "HOLD_N"}, (14.2, 88.2), 0, block=B)
b.res("R11", "100", {1: "HOLD_OUT", 2: "CELL_C"}, (11.0, 102.4), 0, block=B)
B = "Cell current to voltage"
b.res("R12", "33", {1: "CELL_W", 2: "SUM"}, (20.6, 88.2), 0, block=B)
b.add("U4", "Amplifier_Operational:MCP6001-OT", "Package_TO_SOT_SMD:SOT-23-5", "MCP6041", {1: "CELL_OUT", 2: "GND", 3: "VREF", 4: "SUM", 5: "+3V3"}, (21.4, 98.0), 0, "MCP6041T-I/OT", "Nanopower operational amplifier, SOT-23-5", B)
b.cap("C7", "100nF", {1: "+3V3", 2: "GND"}, (21.4, 102.0), 180, block=B)
b.res("R13", "4.7k", {1: "CELL_OUT", 2: "SUM"}, (20.6, 94.0), 0, block=B)
b.cap("C5", "1uF", {1: "CELL_OUT", 2: "SUM"}, (20.6, 91.0), 0, block=B)
B = "Converter"
b.add("U5", "Analog_ADC:ADS1115IDGS", "Package_SO:TSSOP-10_3x3mm_P0.5mm", "ADS1115", {1: "GND", 2: None, 3: "GND", 4: "CELL_OUT", 5: "SUM", 6: "HOLD_OUT", 7: "VREF", 8: "+3V3", 9: "SDA", 10: "SCL"}, (29.0, 94.0), 0, "ADS1115IDGSR", "16-bit converter, VSSOP-10", B)
b.cap("C8", "100nF", {1: "+3V3", 2: "GND"}, (29.0, 98.6), 0, block=B)
b.res("R14", "10k", {1: "+3V3", 2: "SCL"}, (29.4, 88.6), 0, block=B)
b.res("R15", "10k", {1: "+3V3", 2: "SDA"}, (29.4, 85.8), 0, block=B)
run(b)
