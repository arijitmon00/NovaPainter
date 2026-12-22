# CPU paint canvas core

The paint canvas applies brush dabs to an RGBA float image using source-over
alpha compositing and a circular hardness falloff. A hard brush has a constant
interior; a soft brush smoothly fades from the hardness radius to the edge.

This is a CPU reference implementation for validating paint semantics before
adding GPU texture storage and Vulkan compute or graphics painting.

## Current limitations

- Canvas coordinates are integer pixel coordinates with dab centers in pixel
  space; no UV seam handling, 3D projection, texture tiling or UDIM routing.
- Only RGBA float canvases and solid brush colors are supported.
- Brush alpha textures, smudge, clone, symmetry, layer-aware paint targets,
  undo/redo and mipmap updates are not implemented.
- This module does not allocate Vulkan images, stage uploads or paint on GPU.
- Flow is applied per dab; the caller controls dab spacing and stroke accumulation.

## Build and test

The default CMake test build includes paint canvas tests. The tests cover hard
and soft dabs, alpha compositing, untouched pixels and invalid inputs.
