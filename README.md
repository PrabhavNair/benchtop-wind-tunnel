# Benchtop Wind Tunnel

A 3D-printed suction wind tunnel with a honeycomb flow straightener and an ESP32-controlled fan. The project also includes a CFD model of the tunnel with a 1:65-scale car.

> **Work in progress:** The parts are printed. Assembly and mist testing are next.

## Overview

The tunnel is designed to provide a visible way to study airflow around a small car model. Air is drawn through the test section by the fan, while the honeycomb flow straightener is intended to help even out the incoming flow. A CFD model provides a simulation to compare with the physical tunnel once testing is underway.

## Design

The tunnel and its components are designed for 3D printing. The test article in the CFD model is a 1:65-scale car. Detailed dimensions, print settings, and design files will be documented here as they are added to the repository.

## Electronics

An ESP32 controls the fan. Wiring details and the fan-control firmware will be added under `firmware/`.

## CFD

The CFD work models the tunnel with a 1:65-scale car inside. The fluid-volume setup, simulation notes, results images, and force plot will be added under `cfd/` and `images/`. Simulation results are not yet documented.

## What went wrong

Assembly and mist testing have not started yet, so there are no test problems or fixes to report.

## Next steps

- Assemble the tunnel and run the mist test.
- Compare the mist photo against the CFD streamlines.
- Add a pitot tube to measure real airspeed.

## Repository layout

The following directories are planned for the project files:

- `cad/`: printable STL files
- `firmware/`: ESP32 fan controller
- `cfd/`: fluid-volume script and simulation notes
- `images/`: renders and photos
