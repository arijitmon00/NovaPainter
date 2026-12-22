# Material Layer Core

The material core provides a renderer-independent data model for non-destructive
PBR channel layers. It is intentionally independent of Qt and Vulkan so it can
be unit-tested without a GPU.

## Channels

- Base Color
- Roughness
- Metallic
- Normal
- Height
- Opacity
- Emissive
- Ambient Occlusion

## Layer behavior

Each layer contains a name, visibility, opacity, blend mode, zero or more
channel images, and an optional single-channel grayscale mask. Layers composite
from bottom to top. Supported blend modes are Normal, Multiply, Add, and Screen.
Opacity and mask are combined to compute the effective layer contribution.

Image data currently uses normalized floating-point components. Images must
have matching dimensions and component counts when composited. Layer channels
must have matching width and height. Masks must be single-channel and match
their layer dimensions.

The stack supports add, replace, remove, reorder, visibility, opacity, and
per-channel compositing. The API returns errors for invalid inputs instead of
silently accepting malformed image buffers.

## Build and test

The material core is included in the default CMake build:

    cmake -S . -B build -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## Not implemented yet

This is the CPU-side layer/compositing foundation, not the full painting
system. It does not yet include GPU texture storage, brush strokes, layer
folders, masks as editable procedural graphs, color management, file decoding,
undo/redo, serialization, or a Qt layer-panel UI. Normal-map blending also
needs a dedicated vector-aware implementation; the current generic blend
operators are intended as initial scalar/color compositing modes.
