# Auto-Firefighter BLE Rover

A 4WD mobile robotics prototype built around an Arduino Uno. The rover combines BLE teleoperation with automatic flame-triggered water-pump activation and a servo-driven nozzle sweep.

> **Safety note:** This is an educational demonstration prototype, not a certified fire-extinguishing or life-safety device. Do not use it in place of a certified extinguisher, alarm, or trained emergency personnel. Do not test near people, flammable materials, or an uncontrolled fire.

## Project overview

- **Controller:** Arduino Uno (ATmega328P)
- **Wireless control:** BLE UART using the BLE Joystick Pro app
- **Motor driver:** L298N for the four DC wheel motors
- **Flame detection:** Two digital IR flame sensors on A0 and A1 (active-LOW)
- **Water delivery:** Active-LOW relay switches the water pump
- **Nozzle movement:** Servo on D9, sweeping from 30° to 150°
- **Serial fallback:** USB Serial Monitor at 9600 baud

When either flame sensor detects a flame, the Arduino activates the pump relay and sweeps the nozzle. Flame detection takes priority over manual relay and servo overrides. A 300 ms movement-command timeout stops the rover if fresh drive commands stop arriving.

## System architecture

![System architecture](architecture/system-architecture.png)

Phone app → BLE UART → Arduino Uno. The Arduino controls the L298N motor driver and four DC motors, reads the two IR flame sensors, drives the nozzle servo, and controls the water-pump relay.

## Hardware

| Quantity | Component | Purpose |
|---:|---|---|
| 1 | Arduino Uno (ATmega328P) | Main controller |
| 1 | L298N dual H-bridge driver | Drives left and right motor pairs |
| 4 | DC geared motors and wheels | 4WD mobility |
| 1 | BLE serial module | Wireless UART connection |
| 1 set | 1 kΩ + 2 kΩ resistors | Voltage divider for Arduino TX to BLE RXD |
| 2 | IR flame sensor modules | Digital flame detection |
| 1 | Hobby servo motor | Nozzle positioning |
| 1 | 5 V active-LOW relay module | Water-pump switching |
| 1 | Water pump, tank and tubing | Water delivery |
| 1 set | Battery pack and wiring | Power |

## Arduino pin mapping

| Subsystem | Signal | Arduino pin |
|---|---|---|
| BLE UART | TXD (BLE → Arduino RX) | D2 |
| BLE UART | RXD (Arduino TX through voltage divider) | D3 |
| BLE power | VCC / GND | 5V / GND |
| L298N left | ENA / IN1 / IN2 | D5 / D6 / D7 |
| L298N right | IN3 / IN4 / ENB | D8 / D4 / D11 |
| Flame sensor 1 | DO | A0 |
| Flame sensor 2 | DO | A1 |
| Nozzle servo | Signal | D9 |
| Water-pump relay | IN | D12 |

The relay switches the **water pump**; it is not the motor driver. The L298N drives the wheel motors.

## BLE / Serial commands

| Command | Action |
|---|---|
| `f` or `w` | Forward |
| `b` or `s` | Backward |
| `l` or `a` | Turn left |
| `r` or `d` | Turn right |
| `x` or `q` | Stop |
| `m` | Manual pump ON (when no flame is detected) |
| `n` | Manual pump OFF (when no flame is detected) |
| `o` | Manual servo sweep (when no flame is detected) |
| `p` | Center servo at 90° |
| `z` | Clear manual overrides |

## Repository contents

- `docs/` — project documentation PDF
- `architecture/` — system architecture diagram
- `images/` — add rover build photographs here
- `videos/` — add the demonstration video here
- `firmware/` — add the exact Arduino `.ino` sketch used in the working build here

## Setup and demonstration

1. Review the wiring and safety notes in the PDF in `docs/`.
2. Add the Arduino sketch used by your working prototype to `firmware/`.
3. Verify motor direction and stop behavior with the wheels lifted off the ground.
4. Test BLE communication at 9600 baud.
5. Test each flame sensor and the servo without water first.
6. Test the relay with the pump supply disconnected before testing the pump in a controlled, dry, low-risk environment.
7. Add build photos to `images/` and the demonstration video to `videos/`.

## Safety

Use suitable external supplies for motors, pump, and servo according to their ratings. Do not draw motor or pump current from an Arduino I/O pin or the Arduino 5 V pin. Protect electronics from splashes, insulate exposed terminals, remove power before changing wiring, and keep high-current wiring safely routed.

IR flame sensors can be affected by ambient light, distance, angle, and reflections. The prototype has not been validated for real fire response.

## Author

**Thirupathi Aashrith**  
Electronics and Communication Engineering (ECE)

## License

A license has not yet been selected. Add a `LICENSE` file before describing the repository as open source.
