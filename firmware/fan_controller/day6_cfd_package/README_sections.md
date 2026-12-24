## Overview

![CFD streamlines over the scale car](images/cfd_streamlines.png)

A desk-sized suction wind tunnel: a 120 mm PC fan at the exit pulls air through a 3D-printed honeycomb straightener and a 114 mm square test section. Before building it, I modelled the whole tunnel in CFD with a 1:65 scale car inside to check the flow quality and see what the model would experience.

## CFD

Full setup and numbers: [`cfd/README.md`](cfd/README.md). Steady k-ω SST in SimScale, 6.4M cells.

![Velocity on the centerline](images/cfd_velocity_slice.png)
*Velocity on the tunnel centerline. Core flow runs about 2 to 2.5 m/s; a slow wake trails the car.*

![Surface pressure on the car](images/cfd_car_pressure.png)
*Surface pressure: stagnation on the nose (red), suction where the flow wraps the front edge (blue).*

![Pressure on the tunnel walls](images/cfd_tunnel_pressure.png)
*Most of the pressure drop happens across the straightener.*

![Cross-section past the straightener](images/cfd_cross_section.png)
*Cross-section 23 mm past the straightener. The 64 cell jets are still distinct, so the flow reaching the car isn't uniform yet.*

![Drag and lift on the car](images/cfd_forces.png)
*Drag and lift on the car. Mean drag about 0.30 mN, but it swings by ±0.23 mN.*

## What went wrong

- **The air volume wouldn't extract.** SimScale's flow-volume extraction failed four times on the assembly (gaps between parts, a straightener face flush with the inlet, bad seed faces). I wrote [`cfd/build_fluid.py`](cfd/build_fluid.py) to build the fluid solid directly with OpenCascade instead.
- **The first mesh never finished.** The 30,000-face car turned every triangle into a CAD face and meshing stalled. Decimating it to 6,000 faces (volume change under 0.2%) fixed it.
- **The first run stopped at 0%.** Swapping geometry had remapped the inlet and outlet onto tiny car faces that the mesher removed. Reassigning them to one face each fixed it.
- **The forces never settled.** The wake sheds vortices at this Reynolds number, so I report averaged forces with their spread instead of a drag coefficient. A transient run would be needed for a real Cd.
- **Design finding:** the straightener's jets haven't mixed out by the time air reaches the car. Next version: a longer settling section or a fine screen after the honeycomb.
