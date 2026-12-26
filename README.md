# Benchtop Wind Tunnel

3D-printed suction wind tunnel with ESP32 fan control and a 6.4M-cell SimScale CFD model of a 1:65 scale car

> 🛠️ Work in progress. Parts are printed; assembly and mist testing are next.

## Overview

![CFD streamlines over the scale car](images/cfd_streamlines.png)

A desk-sized suction wind tunnel: a 120 mm PC fan at the exit pulls air through a 3D-printed honeycomb straightener and a 114 mm square test section. Before building it, I modelled the whole tunnel in CFD with a 1:65 scale car inside to check the flow quality and see what the model would experience.

## Design

Suction layout: the fan sits at the exit and pulls air through, so the flow entering the test section isn't disturbed by the fan. A honeycomb straightener at the inlet evens out the flow first.

| Part                   | File                                                     | Key dimensions                                                                                                              |
| ---------------------- | -------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| Tunnel body            | [`cad/tunnel_body.STL`](cad/tunnel_body.STL)             | 120 × 120 × 200 mm, 3 mm walls, 114 × 114 mm test section                                                                   |
| Flow straightener      | [`cad/flow_straightener.STL`](cad/flow_straightener.STL) | 113 × 113 × 30 mm; 8 × 8 grid of 8 mm square cells at 13.5 mm pitch (L/D 3.75); friction fit with 0.5 mm clearance per side |
| Fan mount              | [`cad/fan_mount.STL`](cad/fan_mount.STL)                 | 120 × 120 × 5 mm plate, Ø100 mm opening, Ø4.5 mm holes on a 105 mm square pattern (ARCTIC P12)                              |
| Inlet frame (optional) | [`cad/inlet_frame.STL`](cad/inlet_frame.STL)             | 124 mm outer, 108 mm opening, 3 mm deep; not needed since the straightener holds by friction                                |

**Printing:** black PLA at the Rutgers Makerspace, $16.59 for all four parts.

**Total build cost:** $140.37, including the printed parts, ESP32 kit, fan, power supply, pressure sensor, wiring and hardware.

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

Full setup and numbers: [`cfd/README.md`](cfd/README.md). Steady k-ω SST in SimScale, 6.4M cells.

![Velocity on the centerline](images/cfd_velocity_slice.png)
_Velocity on the tunnel centerline. Core flow runs about 2 to 2.5 m/s; a slow wake trails the car._

![Surface pressure on the car](images/cfd_car_pressure.png)
_Surface pressure: stagnation on the nose (red), suction where the flow wraps the front edge (blue)._

![Pressure on the tunnel walls](images/cfd_tunnel_pressure.png)
_Most of the pressure drop happens across the straightener._

![Cross-section past the straightener](images/cfd_cross_section.png)
_Cross-section 23 mm past the straightener. The 64 cell jets are still distinct, so the flow reaching the car isn't uniform yet._

![Drag and lift on the car](images/cfd_forces.png)
_Drag and lift on the car. Mean drag about 0.30 mN, but it swings by ±0.23 mN._

## What went wrong

- **The air volume wouldn't extract.** SimScale's flow-volume extraction failed four times on the assembly (gaps between parts, a straightener face flush with the inlet, bad seed faces). I wrote [`cfd/build_fluid.py`](cfd/build_fluid.py) to build the fluid solid directly with OpenCascade instead.
- **The first mesh never finished.** The 30,000-face car turned every triangle into a CAD face and meshing stalled. Decimating it to 6,000 faces (volume change under 0.2%) fixed it.
- **The first run stopped at 0%.** Swapping geometry had remapped the inlet and outlet onto tiny car faces that the mesher removed. Reassigning them to one face each fixed it.
- **The forces never settled.** The wake sheds vortices at this Reynolds number, so I report averaged forces with their spread instead of a drag coefficient. A transient run would be needed for a real Cd.
- **Design finding:** the straightener's jets haven't mixed out by the time air reaches the car. Next version: a longer settling section or a fine screen after the honeycomb.

## Next steps

- Assemble the tunnel and run the mist test
- Compare the mist photo against the CFD streamlines
- Add a pitot tube to measure real airspeed

## Repo layout

- `cad/`: printable STL files
- `firmware/`: ESP32 fan controller
- `cfd/`: fluid-volume script and simulation notes
- `images/`: renders and photos
