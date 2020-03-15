# Self-Balancing Robot

A two-wheeled robot that balances by itself, using an Arduino Nano, an MPU6050 motion sensor and PID control.

## How it works

- A complementary filter combines the gyro and accelerometer into a tilt angle.
- A PID loop runs every 5 ms and drives the wheels to keep the robot upright.
- The wheel encoders shift the target angle so it holds its position.
- The motors switch off if it falls, gets stuck or loses the sensor.

## Wiring

![Wiring diagram](docs/wiring.svg)

Mount the MPU6050 flat near the axle, chip side up, with its X arrow pointing forward.

Parts are listed in [docs/parts.md](docs/parts.md).

## How to run

1. Upload `tests/tilt_test` and open the Serial Plotter at 115200 baud. The angle should go up when the robot leans forward. Set `BALANCE_ANGLE` in `balance_bot.ino` to the filtered angle (second line) at the balance point.
2. With the wheels off the ground, upload `tests/motor_test`, switch on the battery and open the Serial Monitor. Forward counts should be positive. If not, swap the motor or encoder wires. Set `MIN_PWM` to the value where the wheels start to turn.
3. Upload `balance_bot`, unplug the USB cable and lay the robot down.
4. Switch it on and keep it still until the LED turns off. Hold it upright until the LED turns on, then let go.

Keep the battery off while uploading. If you pick the robot up while it is balancing, lay it down before starting again.

## Tuning

Raise `KP` until it rocks steadily, then `KD` to calm it. Use `KV` and `KX` to stop it rolling away, and add `KI` last.

Made by Jayam Srivastava
