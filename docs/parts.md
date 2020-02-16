# Parts list

| Part | Qty | Notes |
|---|---|---|
| Arduino Nano (ATmega328P) | 1 | 5 V, 16 MHz |
| MPU6050 module | 1 | With its own 3.3 V regulator, such as the GY-521 |
| TB6612FNG motor driver | 1 | |
| 12 V gear motor with encoder | 2 | About 300 RPM, 34:1 gearbox, 11 pulses per motor turn, stall current below 3 A |
| Rubber wheel, 65 mm | 2 | |
| Protected 3-cell Li-ion pack, 11.1 V | 1 | |
| 5 V regulator | 1 | At least 500 mA, rated for 12.6 V input |
| Power switch | 1 | |
| 100 uF capacitor, 25 V | 1 | Across VM and GND at the motor driver |
| Acrylic plate | 3 | Motors below, electronics in the middle, battery on top |
| Threaded rods or standoffs | 4 | |
| Perfboard, jumper wires, foam bumpers | - | |

For a different motor or wheel, change `CPR` and `WHEEL_DIA` in the code.
