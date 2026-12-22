# Brush stroke input core

This module converts pointer or tablet samples into evenly spaced brush dabs.
It is renderer-independent and intended for a future Qt input controller and
Vulkan paint backend.

## Current behavior

- Validates brush diameter, spacing, opacity, flow and hardness.
- Interpolates position, pressure and tilt between input samples.
- Spaces dabs by a fraction of brush diameter and carries spacing remainder
  across input segments to avoid gaps at event boundaries.
- Pressure scales dab radius and opacity.
- Enforces a configurable maximum dab count to avoid unbounded allocations.

## Coordinate and rendering contract

Coordinates are passed through unchanged in caller-selected paint-space units.
The module does not map screen coordinates to UVs or 3D surfaces, rasterize
stamps, blend texture pixels, handle brush alpha textures, or upload GPU data.
Flow and hardness are carried in each dab for the renderer; this core does not
interpret pixel-level falloff. Tilt is interpolated but does not yet alter the
dab footprint.

## Build and test

The default CMake build includes the brush stroke test executable in CTest.
generate_dabs returns an error instead of a partial stroke for invalid input
or when the configured dab limit is exceeded.
