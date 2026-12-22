# Imported mesh Vulkan viewport status

The desktop app now has a source-level path from Assimp model import to Vulkan indexed drawing:

1. The Assimp loader reads triangulated OBJ/FBX mesh vertices and indices.
2. The viewport recenters and scales the imported positions to fit the preview.
3. Vertex data is packed as position (3 floats), normal (3 floats), and UV0 (2 floats).
4. The renderer creates host-visible Vulkan vertex and index buffers and uploads the data.
5. The graphics pipeline declares the three vertex attributes and draws with vkCmdDrawIndexed.
6. Left/middle drag orbits, right drag pans, and the mouse wheel zooms.

## Current limitations

- This is a first geometry-preview path, not a production renderer.
- Only the first UV channel is passed through; materials, textures, skinning, animation, and node transforms are not yet rendered.
- The viewport uses a simple neutral lighting shader; PBR material display is not implemented.
- Buffer replacement currently waits for the device to become idle. This is safe for the infrequent import action but not a final streaming strategy.
- No Windows build or runtime test is claimed. Build with the optional model-import feature enabled and verify on a Vulkan 1.3-capable GPU.
- If a mesh has no normals, the current shader's lighting may be unreliable; the Assimp loader requests generated smooth normals.

## Build options

Configure the desktop application with `NOVA_BUILD_APP=ON` and `NOVA_WITH_MODEL_IMPORT=ON`, with Qt 6.5+, Vulkan SDK (including `glslc`), and an Assimp CMake package installed. The app target then exposes **File > Import 3D Model...** for OBJ and FBX.

This document records source implementation only. It does not certify successful compilation or execution.

## Material preview controls (initial stage)

The toolbar now exposes **Metal** and **Roughness** sliders. They update viewport push constants and drive a simple direct-light shader response using imported mesh normals. This is a preview aid, not a complete physically based renderer: there is no image-based lighting, tone mapping, texture sampling, calibrated energy conservation, or material asset system yet. The UV attribute is passed to the fragment shader but is not currently used to sample a texture.

