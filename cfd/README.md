# CFD setup

Simulated in SimScale (free Community plan).

| Setting | Value |
|---|---|
| Solver | Incompressible, steady-state, k-ω SST |
| Geometry | One fluid solid built by [`build_fluid.py`](build_fluid.py): bore − straightener + fan opening − car |
| Inlet | Atmospheric pressure, on the open inlet face |
| Outlet | 2.3 m/s velocity on the Ø100 mm fan opening |
| Walls | No-slip (tunnel, straightener, car) |
| Mesh | Hex-dominant, coarse base with a 1 mm region refinement around the car and 0.1 to 0.5 mm surface refinement on the car; 6.4M cells, no boundary layers |
| Car | E-12 concept car, shrink-wrapped to a watertight mesh, scaled 1:65 (75 × 33.6 × 17.4 mm), decimated to 6,000 faces; 3.8% blockage |
| Iterations | 1,000 |
| Numerics | 1 non-orthogonal corrector; limited (0.33) Laplacian scheme for the few cells above 88° non-orthogonality |
| Cost | Mesh: 83 min, 11.1 core hours. Run: 126 min, 16.8 core hours |

## Results summary

| Quantity | Mean (iterations 500 to 1,000) | Spread (±1σ) |
|---|---|---|
| Drag on car | 0.30 mN | 0.23 mN |
| Lift on car | 0.37 mN | 0.16 mN |

Residuals plateaued around 1e-2 and the forces oscillate throughout the run.
At this size and speed (Reynolds number about 10,000) the wake sheds vortices,
which a steady solver can't settle, so no drag coefficient is claimed.

## Car model
The car is derived from the "E12 concept" model on GrabCAD (by amigodesigns).
The mesh isn't included here because of the original model's license;
download it from GrabCAD to reproduce the geometry.
