# Gas Cell Monitor

A small box for an indoor wall that beeps when its gas cell reacts to too much **ammonia, hydrogen sulfide or chlorine**, or to too little or too much **oxygen** in the air. It watches one gas at a time. The cell sits in a cartridge that remembers its own calibration, so you can take one out and put another in. It reports by radio too, and runs from a battery pack that snaps out to charge from a USB cable.

It suits the fixed indoor points of cold stores with ammonia plants, water and sewage treatment, chlorine rooms, biogas and dairy plants, poultry houses, tanneries, paper mills, and stores for nitrogen or oxygen.

> [!CAUTION]
> **This is an uncertified proof of concept. It must not replace a certified gas detector.** Nobody has tested it with any gas. Do not rely on it to protect anybody.
>
> - **Never use it to decide whether somebody may enter a tank, pit, sewer, silo or other closed space.** People die there within minutes, and so do those who climb in to help. That needs a certified portable instrument, trained people and a permit.
> - **Not for places with explosive gas or dust.** Ammonia and hydrogen sulfide can burn and explode, and this unit has no explosion protection.
> - **Never use it to stop a machine or close a valve.** It may take minutes to warn, and a radio message can be lost.
> - **Never test it with gas yourself**, and never make any of these gases, for example by mixing cleaning products. Such tests belong in a laboratory that is equipped for them. There is a [harmless check of the electronics](#checking-it-without-gas) below.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

![The closed monitor: the cell cartridge at the back, a red test button, and the battery pack under its turning bar](docs/images/closed.png)

The case is 84 × 111 × 24 mm, and 33 mm at the cartridge.

The monitor's circuit board:

![Top and bottom of the monitor's circuit board, without the two radio boards](docs/images/pcb.png)

![The monitor's circuit board with the two radio boards, the buzzer and the plugs](docs/images/pcb_assembled.png)

The cartridge's board:

![Top and bottom of the small cartridge board, with its 7-pin socket](docs/images/pcb_cartridge.png)

## If it sounds, or if people feel ill

Behave as if the gas were real, also when you think that it is a false alarm. Your site's own emergency plan comes first. Without one:

1. Leave at once and take everybody with you, away from the source and against the wind. **Do not go back for things, and do not go in after somebody who has collapsed.** That needs breathing apparatus.
2. If the alarm is for too much oxygen, or for ammonia or hydrogen sulfide in a strong concentration, avoid flames, smoking and switches.
3. Call 112 from outside, and name the gas. Anybody who coughs, has burning eyes, feels dizzy or has fainted needs medical help, also if they feel better outside. Lung damage from chlorine or ammonia can show hours later.
4. Nobody goes back in until someone qualified has measured with a certified instrument.

**Don't trust your nose.** Hydrogen sulfide switches off the sense of smell, and lack of oxygen has no smell and no warning signs.

## What it does

- **Beeps by itself**, with or without the receiver. The alarm also runs while the radio is busy.
- **Reports** to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass it on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway instead.
- **Takes a calibrated cartridge.** Each one holds a cell and a small memory with the gas, the strength of the cell's signal and its zero. The monitor reads it and sets itself to the right gas.
- **Tests whether its cell is there**, every six hours and after a press of the button. It also checks its own measuring circuit every minute. If something is wrong, it chirps and reports `sensor_fault`.
- **Has a button** that sounds the buzzer without the program's help, tests the radio and the cell's connection, and silences an alarm for five minutes. It can't silence a level of twice the limit or more.

## What it can't do

- **Notice a worn-out cell.** The self-test shows that a cell is connected. It does **not** show that the cell still reacts to its gas. Only a test with gas shows that.
- **Watch two gases at once.** Use one unit for each gas.
- **Tell gases apart.** Each cell also reacts to some others. Chlorine cells react to bleach fumes and other oxidisers, and hydrogen sulfide can hide chlorine. Your cell's data sheet has the list.
- **Warn instantly.** A cell needs up to about a minute and a half to show most of a change, by its data sheet, and the gas first has to reach it.
- **Warn in its first five minutes** after the pack or a cartridge goes in, while the cell settles.
- **Work without its pack.** While the pack is out, there is no alarm at all, and nothing sounds to tell you.
- **Stay exact.** It does not correct for temperature. Cells lose strength with time, often 0.5 to 2 % a month, and moist air lowers the oxygen figure a little.
- **Wake or reach everybody.** Its beeper is small, and we have not measured how loud it is. A noisy plant room needs a siren.

## How it fits together

![Cutaway of the gas monitor on a wall, with its front taken off: the round cell in its vented chamber with the cartridge board below it, the buzzer, the measuring board and the radio above the battery pack](docs/images/cutaway.png)

![Exploded view of the gas monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the hand-wired version. A [circuit board](#circuit-boards) can take the place of its wiring. Small details on the bought boards are simplified, and wires, screws and the spring contacts are left out. The cutaway leaves out the turning bar too.

## Parts and cost

About **₹2,950 without a cell**, before delivery, if you have a phone charger and cable. With a hydrogen sulfide cell it is about ₹8,750. Prices were in search results for Indian shops in December 2026, and those marked "est." are our estimates. The receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| ADS1115 converter board ([Probots](https://probots.co.in/ads1115-adc-16-bit-amplifier-4-channel-converter-module.html)) | 125 |
| Microchip MCP6042-I/P, a double amplifier in an 8-pin DIP case. No Indian price found | 150 (est.) |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Push button PBS-110, normally open, 7 mm thread ([FlyRobo](https://www.flyrobo.in/pbs-110-push-button-switch-press-through-green)) | 29 |
| Active buzzer board, 3.3 to 5 V, **LOW = on** ([Robocraze](https://robocraze.com/products/active-buzzer-module)) | 25 |
| TP4056 charger board, USB-C, with protection ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which nobody has made or tested yet | 18 |
| Resistors, 1 %: 33 Ω, 100 Ω, 4.7 kΩ, 2 × 10 kΩ, 390 kΩ, 1 MΩ, 10 MΩ. Ceramic capacitors: 3 × 100 nF, 1 × 1 µF | 45 (est.) |
| Prototype board with holes, about 34 × 30 mm, and an 8-pin chip socket | 30 (est.) |
| Screws: 3 M2.5 × 8 mm and 2 M2.5 × 12 mm pan head, 4 M2.5 × 8 mm countersunk, 3 M2 × 8 mm, 1 M3 × 16 mm pan head | 45 (est.) |
| About 100 g of PETG filament | 120 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, epoxy, 3 wall screws of 4 mm with plugs that suit your wall. Heads at most 7.5 mm wide and 3 mm high | 185 (est.) |
| **For each cartridge:** 24LC02 memory, MMBFJ177 transistor, 10 kΩ, 1 MΩ, 100 nF, three single pin sockets that fit the cell's pins, a [small circuit board](#circuit-boards) with its 7-pin XH socket, and a 7-wire cable with an XH plug | 150 (est.) |
| **For each cartridge:** the cell, from the table below | see below |
| For the check: a 1000 µF capacitor, a 100 kΩ, a 1 MΩ and a 24 kΩ resistor | 20 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

### The cells

Buy an electrochemical cell of the **4-series size: 20 mm across, about 16.6 mm high, for zero bias**, with its own certificate or a sensitivity on its label.

| Gas | Setting `gas_type` | Cells that fit by their published figures | Signal for each ppm |
|---|---|---|---|
| Ammonia | 1 | City Technology / Honeywell 4NH3-100 for **zero bias** (order code CLE-1012-401, not -400), EC Sense EC4-NH3-100 | about 30 to 135 nA |
| Hydrogen sulfide | 2 | SGX-4H2S-100, Winsen ME4-H2S, Empere NE4-H2S-100 ([Empere](https://empere.in), about ₹5,800 with tax, two to four weeks) | about 700 to 1200 nA |
| Chlorine | 3 | SGX-4CL2. **Not** the Winsen ME4-Cl2, which is 32 mm wide | about 600 nA |
| Oxygen | 4 | SGX-4OX, City Technology 4OXV, a galvanic cell with two pins | about 0.1 mA in air |

We found no Indian price for ammonia, chlorine and oxygen cells: ask the makers' distributors. **We read these figures in search results and shop pages, not in the data sheets themselves.** Check the size, the pins, the bias and the signal in the sheet of the cell that you buy. A cell that needs a bias voltage doesn't work here.

## Printing

> [!TIP]
> Measure the gas cell, the spring contacts, the boards and the battery before you print. If yours differ, change `cell_d` and `cell_h` in [`cartridge.part.txt`](hardware/source/cartridge.part.txt), `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a battery of 50 × 34 × 10 mm and leaves about 2 mm above it, because these vary and swell a little with age. Do not press in a larger one.

**Print one pack first and try its latch,** because the way it lets go was calculated and not tried.

PETG, 4 walls, 0.2 mm layers. Not PLA: the battery's charger gets warm and the latch bends often. Nothing should need supports, and the files already lie the right way up.

| File in [`hardware/stl`](hardware/stl) | Copies | Infill |
|---|---|---|
| `case.stl` | 1 | 25 % |
| `lid.stl` | 1 | 30 % |
| `cartridge.stl` | 1 for each cell | 40 % |
| `clamp.stl` | 1 for each cell | 60 % |
| `pack_shell.stl` | 1. **Print and build a second pack**, so that you can swap them | 30 % |
| `pack_cover.stl` | 1, or 2 with a second pack | 60 % |
| `pack_lock.stl`, the turning bar | 1 | 60 % |

[`gas_cell_monitor_plate.3mf`](hardware/gas_cell_monitor_plate.3mf) holds one of each, set to PETG, and [`gas_cell_monitor.step`](hardware/gas_cell_monitor.step) is for changing them in a CAD program. The pack is the same as in our other indoor sensors.

### Will it hold?

We simulated the printed parts in PETG at 40 °C. The number says how many times the load the part would carry before it gives way. We aimed for at least 2.

| Load | Weakest part | Times |
|---|---|---|
| 2 kg pull at the edge of the cartridge | cartridge / case | 2.2 / 3.7 |
| 2 kg push with a thumb on the cartridge's vents | cartridge | 2.2 |
| 2 kg push from inside on the cell | clamp | 11 |
| 2 kg pull at the top of the lid | case | 3.1 |
| 2 kg pull at the pack, bar closed | case / bar | 2.8 / 4.2 |
| 2 kg pull at the pack, bar open | case at the tabs / case at the latch | 2.2 / 3.2 |
| A light pull and its own weight for ten years, bar closed | case / bar | 12 / 16 |

These are computer estimates, not a test, and nothing has been printed. They leave out the screws, the wall and its plugs, falls, wear, what the gases do to the plastic, and places hotter than 40 °C. A poor print can be less than half as strong, and then such a pull can break the case.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| MCP6042 pin 8, pin 4 | 3V3, GND, with 100 nF between the two pins |
| "Steady point" | 3V3 through 1 MΩ. GND through 390 kΩ, with 100 nF beside it. ADS1115 A3 |
| Pin 3 | Steady point through 10 kΩ, and D7 through 10 MΩ |
| Pin 2 | Cartridge R through 10 kΩ, and pin 1 through 100 nF |
| Pin 1 | Cartridge C through 100 Ω. ADS1115 A2 |
| Pin 5 | Steady point |
| Pin 6 | Cartridge W through 33 Ω. ADS1115 A1 |
| Pin 7 | Pin 6 through 4.7 kΩ, with 1 µF beside it. ADS1115 A0 |
| ADS1115 board VDD, GND, ADDR, SCL, SDA | 3V3, GND, GND, D6, D7. It must have 10 kΩ from SCL and SDA to VDD, as the usual boards do |
| Buzzer board VCC, GND, I/O | 3V3, GND, D0 |
| Test button | D0 and GND |
| Cartridge plug, pins 1 to 7 | W, GND, R, C, 3V3, D6 (clock), D7 (data) |

On the cartridge:

| Part | Goes to |
|---|---|
| Cell W, R, C | Plug pins 1, 3, 4, with loose pin sockets on short wires |
| 24LC02 memory | 3V3 with 100 nF beside it, GND, clock and data. WP and, on the 8-pin one, A0 to A2 to GND |
| MMBFJ177 | Between W and R. Gate to 3V3 through 10 kΩ, and to GND through 1 MΩ. It joins W and R while there is no power, which keeps a toxic gas cell at rest |
| **Oxygen only** | Leave the MMBFJ177 off, and join R and C. The cell has only two pins. The one that its sheet calls the sensing or working electrode, where oxygen is used up, goes to W. The other, the lead electrode, goes to C |

**Look up which pin is which in the sheet of the cell that you bought.** We could not confirm the positions, and that is why the pins get loose sockets instead of holes in a board. A wrong pin can make the monitor blind to the gas, and the self-test does not find every such mistake.

### Before you join the two boards

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you plug the XIAO and the radio board together.** The radio board has its own small button and resistor on that pin.

1. Solder the battery lead to the BAT pads under the XIAO. The radio board covers them later.
2. Find D0: the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board. If the strip is not soldered on yet, pull that one pin out of it instead.
3. Solder the wire for D0 to the XIAO itself.
4. Plug the boards together. With no battery and no USB, check with a meter that there is not about 10 kΩ between D0 and 3V3.

The radio board uses D1 to D5 and D8 to D10, so leave those free. The currents here are tiny, so clean the solder flux off the measuring board.

## Circuit boards

The pictures of the boards are [at the top of this page](#gas-cell-monitor).

The large board replaces the wiring in the case. The small one, 23 × 19 mm, goes into each cartridge. The program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> These boards have been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review them before you order them.

**Try the shapes on paper first.** Print the paper templates on A4 at 100 % ("Actual size"): [Gas cell monitor board](hardware/pcb/fabrication/gas_cell_monitor_paper_template.pdf), [Gas cell cartridge board](hardware/pcb-cell/fabrication/gas_cell_cartridge_paper_template.pdf). Check the rulers, stick each page on card, cut it out and lay it where the board goes. They show the outline, the screw holes and the height, not the circuit.

The circuit is the one of the wiring diagram, with these differences:

- Two single amplifiers (MCP6041) take the place of the double MCP6042, and the bare ADS1115 chip that of its board.
- The buzzer is a 12 mm active 3 V one on the board, switched by a transistor. We do not know whether it is as loud as the buzzer board.
- A transistor keeps a reversed battery away from the XIAO.
- **D0 is not joined to the radio board, so don't cut the XIAO's D0 pin.** Never plug the radio board straight onto the XIAO when you use this board.

**To order them,** upload [`gas_cell_monitor_gerbers.zip`](hardware/pcb/fabrication/gas_cell_monitor_gerbers.zip) and [`gas_cell_cartridge_gerbers.zip`](hardware/pcb-cell/fabrication/gas_cell_cartridge_gerbers.zip) to a board maker: 2 layers, 1.6 mm thick, lead-free finish. The maker can also fit the small flat parts, from the parts list and the placement file in the same folders. Choose the shop part numbers yourself, and check each part's direction in the maker's preview. The schematic and the assembly drawing show the rest. The KiCad 9 projects are in [`hardware/pcb`](hardware/pcb) and [`hardware/pcb-cell`](hardware/pcb-cell).

**To build the monitor's board:**

1. Solder the small parts, or have the maker do it. Then solder the plugs' sockets and the buzzer by hand, with the buzzer's plus at the + mark. Clean off the flux, above all round U3, U4 and U5.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on, with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the LoRa board. Plug it on **face down, with its own small button at the end marked BUTTON next to "LoRa FACE DOWN"**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before the battery goes near it, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program. Then check the battery plug with a meter, plus to +, and plug it in without USB.

| Plug | Type | Goes to |
|---|---|---|
| BATTERY, J1 | JST PH, 2 pins | The spring contacts in the case. Plus to + |
| BUTTON, J2 | JST XH, 2 pins | The test button, either way round |
| CARTRIDGE, J3 | JST XH, 7 pins | The cartridge, pin 1 to pin 1. The order is W, GND, R, C, 3V3, clock, data. Check the finished cable with a meter |

**To build a cartridge board:** for ammonia, hydrogen sulfide and chlorine, leave R3 off. **For oxygen, fit R3 (0 Ω) and leave Q1 off.** The letters W, R and C on the back belong to the three holes above them. Lead the cell's wires to those holes from the front, over the socket, and solder them. Then cut everything on the back down to less than 1 mm, because only about 1.2 mm is free behind the board.

**In the case,** four posts carry the large board, each with an M2 × 5 mm screw. A longer screw comes through the floor. Cut the soldered pins under the board to 2 mm or less. Drive in the three wall screws before you plug in the cartridge's cable. In the 3D model both boards fit without touching anything else.

**Measure before you order:** we have not confirmed the height of the LoRa board's sockets (8.5 mm assumed), the thickness of both radio boards (1.2 mm), the buzzer's pins (7.6 mm apart), or the pin orders of the SS8550 (1 B, 2 E, 3 C), the MCP6041 (1 out, 2 GND, 3 +in, 4 −in, 5 supply), the 24LC02B (1 clock, 2 GND, 3 data, 4 supply, 5 WP) and the MMBFJ177 (1 D, 2 S, 3 G). Compare them with the sheets of the parts that you buy.

## Loading the firmware

The program loads from the Arduino IDE over USB-C, before you close the case. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/gas_cell_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. A running monitor starts again after two minutes without its alarm program, so an upload has to finish within that time. Pressing reset twice avoids that.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

It beeps once when it starts. **The buzzer board must be one that sounds when its input is LOW.** One that works the other way round would sound all the time and could not be used here.

## Checking it without gas

Do this on the table, **before** you plug in the gas cell. A capacitor and a resistor take its place, so there is no gas. It tests the electronics, the program and the radio. It does **not** show that the cell notices any gas.

1. Connect the cartridge board without its cell. Join its R and C wires, and put the 1000 µF capacitor between them and W, plus side to W. Connect the battery pack.
2. Set `gas_type` and then `cell_pa_per_ppm`, as in [setting up a cartridge](#setting-up-a-cartridge). One long beep says that the cartridge has kept them.
3. Wait six minutes. The receiver shows the gas at 0 and no `sensor_fault`. With oxygen, it sounds the alarm and shows a fault here, because there is no current yet. Press the button to silence it.
4. Add the resistor from the table. Within a few minutes the receiver should show about the figure in the table. Ammonia, hydrogen sulfide and chlorine sound the alarm.
5. Take the resistor away. The alarm ends after a few minutes.
6. For ammonia, hydrogen sulfide and chlorine, take the capacitor away too, and press the button. It sounds the alarm for four seconds. Within about three minutes the receiver shows `sensor_fault`, and it chirps every minute.

| Gas | Resistor | With this in `cell_pa_per_ppm` | About |
|---|---|---|---|
| Ammonia | 100 kΩ from W to GND | 135000 | 69 ppm |
| Hydrogen sulfide | 100 kΩ from W to GND | 700000 | 13 ppm |
| Chlorine | 1 MΩ from W to 3V3 | 600000 | 4 ppm |
| Oxygen | 24 kΩ from W to 3V3 | 478 | 20.7 % |

If a step goes differently, do not use the unit until you have found out why. Afterwards, enter the real numbers of your cell. Never try to finish the check with real gas.

## Putting it together

> [!WARNING]
> **Gas cells hold acid or other harmful liquids, and oxygen cells hold lead.** Do not open, solder, drop or squeeze one. If it leaks, wear gloves, keep it off skin and eyes, rinse with plenty of water, and do not use it again. Keep it away from solvents, alcohol, glue fumes and silicone. Do not cover its opening.

1. Let the printed parts and all glue air for a few days before you plug in a gas cell.
2. **The cartridge:** solder short wires to the pin sockets, insulate them, and mark W, R and C. Slide the board into its rails, with its socket toward the open end and its parts away from the cell. Push the sockets onto the cell's pins, set the cell into its tube with its opening toward the vents, and screw on the clamp with three M2 × 8 screws. Write the gas and the date into the field on the front.
3. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
4. Wire the pack: battery red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the battery's bare wires apart all the time, and do not solder onto the battery itself.
5. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover, and charge the pack until its light shows that it is full.
6. Stick in the measuring board, the buzzer under its slots, and the radio, or screw in the [circuit board](#circuit-boards) in their place. If one of the small posts on the floor is in the way of your own boards, cut it off. Keep the antenna flat along the outer wall, away from the battery and outside the cell's chamber.
7. Do the check above.
8. Fit the button into the lid.
9. Screw the case to the wall with all three screws, with the lid still off: two behind the pack, and one beside the measuring board. Drive them in fully, so that their heads can't press on the battery.
10. Lay the cartridge's cable into the notch of the chamber's wall, and seal the notch with a little foam, so that little gas gets to the electronics. Put on the lid, with the plug led out through its opening. Four countersunk screws hold it.
11. Plug the cartridge in, lower it into the lid, and fix it with two M2.5 × 12 screws. They cut into the plastic, so turn them gently, and after many changes print a new case.
12. Screw the bar onto the lid with the M3 × 16 screw, just tight enough that it still turns by hand but does not turn by itself.
13. Turn the bar aside, toward the sound slots. Put the pack's two tabs into the slots, and press the other end in until it clicks. **Turn the bar over the pack.**
14. Pull at the pack, the cartridge and the lid by hand. Nothing may crack, move or come loose.
15. Press the button in clean air. After a few minutes the receiver should show 0 ppm, or about 20.9 % oxygen, and no fault. If the monitor sounds in clean air for more than ten minutes, take it out of use.

### Where to put it

Ask the person who is responsible for safety at your site. Common points are:

- **Ammonia** gas is lighter than air: high up, near compressors, valves and pumps. A cold leak can first sink.
- **Chlorine** is much heavier: about 30 cm above the floor, near cylinders and dosing pumps. **Hydrogen sulfide** is a little heavier than air: low, but also at the height of people's heads.
- **Oxygen:** at the height of people's heads, near nitrogen, argon, carbon dioxide or oxygen supplies.
- A second unit outside the door, or the receiver in a manned room, lets people know **before** they go in.
- Not in rain, spray, steam or direct sun, not next to a fan or window, and not where it is colder than −20 °C or hotter than 40 °C. Batteries must not be charged below 0 °C.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. Open the card's settings to give it a name and to change its settings.

It reports every 15 minutes, at once when something changes, and every two minutes during an alarm:

| Name | Meaning |
|---|---|
| `ammonia_ppm`, `hydrogen_sulfide_ppm`, `chlorine_ppm` or `air_oxygen_percent` | the level. Small readings within the error show as 0. Left out during a fault and in the first five minutes |
| `alarm` | the alarm is on |
| `sensor_fault` | no cartridge, no numbers in it, no cell, a signal the wrong way, or a fault in the circuit |
| `battery_mv`, `battery_low` | its battery |

The receiver also beeps when it has heard nothing from this monitor for a long time.

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 900 | Time between reports |
| `gas_type` | 2 | 1 ammonia, 2 hydrogen sulfide, 3 chlorine, 4 oxygen. Comes from the cartridge |
| `cell_pa_per_ppm` | 1 (unknown) | The cell's signal for each ppm in picoamperes: its certificate's figure in nA/ppm × 1000. Comes from the cartridge. While it is unknown, the monitor reports a fault |
| `high_gas_ppb` | 10000 | Alarm level in ppb, which is ppm × 1000. Goes back to the first value of the new gas when the gas changes: 25000, 10000 or 500 |
| `low_air_oxygen`, `high_air_oxygen` | 195, 235 | Oxygen alarms in tenths of a percent: 19.5 % and 23.5 % |
| `calibrate` | 0 | For [calibration with gas](#zero-and-calibration) |

There is no setting that turns the sound off. Change these on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO to a computer, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the monitor again, and then it cannot warn for five minutes.

### Setting up a cartridge

Do this once for each new cell. After that the cartridge brings its numbers along, also into another monitor.

1. Set `gas_type`, and let the monitor beep or report once.
2. Set `cell_pa_per_ppm` from the cell's certificate. A cell with 0.72 µA/ppm, which is 720 nA/ppm, needs 720000. For oxygen, divide the current in air by 209000 ppm: 100 µA is 100,000,000 pA, so 478.
3. One long beep: the cartridge has kept them. Three short ones: it has not.
4. Set the zero, below.

To swap cartridges, take the battery pack out, change the cartridge, and put the pack back. The monitor shows the new gas in its settings within seconds and warns again after five minutes. **Always look at the web page after a swap** and check that the gas is the one that you expect.

### Zero and calibration

- **Zero:** in clean outdoor air, after an hour with power, hold the button for 8 to 30 seconds. The buzzer sounds while you hold it. Then one long beep means yes, and three short ones no: the reading was unsteady or too far off. For oxygen this sets 20.9 %. **Never do this where the gas may be present,** because it would hide it.
- **Calibration with gas** is for people who are trained and equipped for it. Let the known gas flow over the cell, and set `calibrate` to its level × 100: 2500 for 25 ppm, or 2090 for 20.9 % oxygen. The monitor waits up to 20 minutes for a steady reading and stores the new signal strength in the cartridge. To repeat it with the same value, set 0 first.
- **How often?** Portable detectors commonly get a short test with gas before each day's use, and calibration at least every six months. We know of nothing that would let this one get by with less. A cell whose signal leaves the usual range is refused.

### What the sounds mean

| Sound | Meaning |
|---|---|
| Four beeps, a pause, and again | Gas alarm. The same for four seconds after a press of the button is the test |
| A chirp every 10 seconds | An alarm that you have silenced. It sounds again after five minutes, or if the level rises |
| A chirp every minute | A fault: no cartridge, no cell, or no numbers for it. **Don't count on a warning now** |
| Two chirps every minute | The battery is low |
| One long beep, or three short ones | Yes or no, after a zero, a calibration or new numbers for a cartridge |

If the cartridge comes loose during an alarm, the alarm goes on until you press the button.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"high_gas_ppb": 5000}`. `{"link": "receiver"}` goes back to the home receiver.

A gateway does not say whether it heard a report, and it limits how often a sensor may send. The home receiver is the better choice here.

## How it decides

The cell gives a tiny current that grows with its gas. The circuit turns it into a voltage, and the program reads that every five seconds. Two readings in a row beyond the limit sound the alarm. It ends after a minute on the good side, with a little margin.

| Gas | First alarm level | Can be set to | Where it comes from |
|---|---|---|---|
| Ammonia | 25 ppm | 5 to 50 ppm | NIOSH's limit for a working day. OSHA's is 50 |
| Hydrogen sulfide | 10 ppm | 2 to 20 ppm | NIOSH's ceiling. OSHA's is 20 |
| Chlorine | 0.5 ppm | 0.3 to 1 ppm | NIOSH's ceiling. OSHA's is 1 |
| Oxygen | below 19.5 %, above 23.5 % | 18 % or more, 25 % or less | OSHA's rule for confined spaces |

These are limits from the USA. India's Factories Act has its own, and your site may have stricter ones, so let the person responsible for safety choose. People can be harmed below these levels too, above all those with lung disease. Hydrogen sulfide smells strongly far below its alarm level.

For the self-test, the program shifts the voltage on the cell by about 3 mV for a moment. A cell that is there answers with a current. That works in our simulation, and a real cell still has to confirm it. An oxygen cell always gives a current, so a figure below 3 % sounds the alarm **and** counts as a fault.

## Battery

By calculation about **a year** on a charge with a toxic gas cell, and about **seven months** with an oxygen cell, which feeds on the battery all the time. This is not measured. Much depends on your buzzer and converter boards: if one has a light that stays on, remove that light, or the pack lasts only weeks. Alarms, cold, and a receiver that is out of reach also shorten it.

**When it chirps twice a minute, swap in a charged second pack at once.** The words "NO PACK = NO ALARM" under the pack are there to remind you. When the pack is empty, the unit goes silent. To take the pack out, turn the bar aside and press the catch at the pack's end toward the pack. Hold the pack, and lift that end. To put one in, tabs in first, then press the other end down until it clicks, and **turn the bar over it again**. Print a part again if it has a crack or white marks.

> [!WARNING]
> - Charge the pack in a safe area, away from the gas, where you can see it, on a hard surface, at room temperature. Its charger board gets warm, so keep the slots open.
> - Do not use a swollen, dented or unprotected battery. If a pack bulges or its cover no longer sits flat, stop using it.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## More cautions

- **Cells wear out.** Makers speak of one to three years, and strong gas uses them up faster. Ammonia cells above all are used up by the gas itself, so in a poultry house that always smells of ammonia one may last only months. Write the date on the cartridge.
- **These gases eat metal.** Hydrogen sulfide, chlorine and ammonia attack copper, solder and contacts. Coat the finished boards with a varnish for electronics, let it air for days before a cell goes near, and keep it off the plugs and the button. Look at the contacts at every cell change.
- **News needs power.** In a power cut the receiver and the internet box usually go off, and then only the beeps tell you.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.
- **Old cells and batteries** are not household waste.

## Packaging

![The open box from above, with the gas cell monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 200 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further. A gas detector is a safety product, so most of that work is testing and approval.

- **Test first, in a gas laboratory:** the response to each gas at several levels, and the time to alarm; heat, cold, dry and damp air; other gases; drift over months. Then whether the self-test tells good cells from bad ones, the battery life, the loudness and the radio's range.
- **Confirm the cells:** pin positions, bias and load for each make, and then give the cartridge a real socket, so that cells need no loose wires.
- **Correct for temperature,** keep the date of the last calibration and the end of the cell's life in the cartridge's memory, and refuse a cartridge that is overdue.
- **Make failure visible:** a small reserve that sounds when the pack is taken out, a light that shows that it works, and a wired siren with a relay for noisy rooms.
- **Electronics and case:** one board with its own certified radio module in place of the two bought radio boards, guard tracks round the cell's inputs, a coating against corrosive gas, encryption on the home link, a sealed case with a dust and splash filter, and a flame-retardant plastic such as UL 94 V-0.
- **Look into:** IEC 62990-1 (toxic gas detectors for workplaces), EN 50104 (oxygen), EN 50271 (software in gas detectors) and, for explosive places, the IEC 60079 series with PESO approval in India. Ask BIS, DGFASLI and a test laboratory what applies in India. Also WPC equipment type approval for the radio, BIS registration for the battery (IS 16046 Part 2), UN 38.3 for shipping lithium batteries, and the rules for battery and electronic waste. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/gas_cell_monitor`](firmware/gas_cell_monitor) | The program. `gas_cell_monitor.ino`, `gas_watch.h`, `two_wire.h` and `converter.h` are about the gas cell. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, the monitor's circuit board in `pcb` and the cartridge's in `pcb-cell`. Each `board.py` describes its board, and needs our board kit, which is not in this repository. The KiCad files work without it |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` runs the program against a simulated cell, converter and cartridge |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
