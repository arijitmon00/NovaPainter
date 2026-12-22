# Interactive viewport controls

The current Qt Vulkan viewport renderer draws a procedural colored cube and
supports basic interactive navigation:

- Left mouse drag: orbit the preview around the object.
- Middle mouse drag: orbit the preview around the object.
- Right mouse drag: pan the preview.
- Mouse wheel: zoom in and out.

The orbit, pan, and zoom values are sent to the vertex shader through Vulkan
push constants. The viewport requests Vulkan API 1.3 and uses a graphics
pipeline compiled from GLSL to SPIR-V by the Vulkan SDK's `glslc`.

## Not implemented yet

- FBX/OBJ scene import and actual imported mesh vertex/index buffers.
- Perspective and orthographic camera mode selection.
- Wireframe mode and PBR material rendering.
- Texture display, painting, and UV editor integration.
- Runtime validation on Windows/NVIDIA hardware.

This milestone is a navigation test around the procedural cube, not a
complete model viewport.
