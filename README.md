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

<!-- Day 5: ESP32 PWM fan control + wiring in /firmware -->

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
