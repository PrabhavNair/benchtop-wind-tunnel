# Benchtop Wind Tunnel

A 3D-printed suction wind tunnel with a honeycomb flow straightener and an ESP32-controlled fan, plus a full CFD model of the tunnel with a 1:65 scale car inside.

> 🛠️ Work in progress. Parts are printed; assembly and mist testing are next.

## Overview

<!-- Day 3: one paragraph + hero image -->

## Design

Suction layout: the fan sits at the exit and pulls air through, so the flow entering the test section isn't disturbed by the fan. A honeycomb straightener at the inlet evens out the flow first.

| Part                   | File                                                     | Key dimensions                                                                                                              |
| ---------------------- | -------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| Tunnel body            | [`cad/tunnel_body.STL`](cad/tunnel_body.STL)             | 120 × 120 × 200 mm, 3 mm walls, 114 × 114 mm test section                                                                   |
| Flow straightener      | [`cad/flow_straightener.STL`](cad/flow_straightener.STL) | 113 × 113 × 30 mm; 8 × 8 grid of 8 mm square cells at 13.5 mm pitch (L/D 3.75); friction fit with 0.5 mm clearance per side |
| Fan mount              | [`cad/fan_mount.STL`](cad/fan_mount.STL)                 | 120 × 120 × 5 mm plate, Ø100 mm opening, Ø4.5 mm holes on a 105 mm square pattern (ARCTIC P12)                              |
| Inlet frame (optional) | [`cad/inlet_frame.STL`](cad/inlet_frame.STL)             | 124 mm outer, 108 mm opening, 3 mm deep; not needed since the straightener holds by friction                                |

**Printing:** black PLA at the Rutgers Makerspace, $16.59 for all four parts.

**Fit checks before printing:** the first straightener was 114 mm, exactly the bore size, so it could never slide in. I reduced it to 113 mm. I also re-centered the fan plate's opening and moved its bolt holes from a 104 mm to a 105 mm pattern to match the fan.

Click any STL above to view it in 3D on GitHub.

## Electronics

An ESP32 drives the fan's PWM line at 25 kHz and reads its tach signal back, so fan speed is both set and measured in software.

| Component          | Part                                              |
| ------------------ | ------------------------------------------------- |
| Controller         | ESP32 (ELEGOO starter kit)                        |
| Fan                | ARCTIC P12 PWM, 120 mm, 4-pin                     |
| Power              | 12 V 3 A supply with screw-terminal barrel jack   |
| Flow visualization | 5 V ultrasonic mist modules (switched on by hand) |

### Wiring

| From          | To                                        |
| ------------- | ----------------------------------------- |
| 12 V supply + | Fan yellow (+12 V)                        |
| 12 V supply − | Fan black (GND) **and** ESP32 GND         |
| ESP32 GPIO 5  | Fan blue (PWM)                            |
| ESP32 GPIO 27 | Fan green (tach, 2 pulses per revolution) |

The ESP32 and the 12 V supply must share ground, or the PWM signal doesn't register. The ESP32 only sends the 3.3 V control signal; the 12 V never touches it. If RPM reads 0, add a 10 kΩ pull-up from GPIO 27 to 3.3 V.

Firmware: [`firmware/fan_controller/fan_controller.ino`](firmware/fan_controller/fan_controller.ino). Serial commands at 115200 baud: `fan <0-255>` sets the speed, `status` prints duty and measured RPM, `sweep` records a duty vs RPM table.

## CFD

<!-- Day 6: setup, results images, force plot in /cfd and /images -->

## What went wrong

<!-- Day 6: problems hit and how they were fixed -->

## Next steps

- Assemble the tunnel and run the mist test
- Compare the mist photo against the CFD streamlines
- Add a pitot tube to measure real airspeed

## Repo layout

- `cad/`: printable STL files
- `firmware/`: ESP32 fan controller
- `cfd/`: fluid-volume script and simulation notes
- `images/`: renders and photos
