# UV Core — implementation status

## Implemented
- Triangle-based UV mesh representation.
- Connected UV island discovery using shared-edge matching and tolerance.
- Per-island translation, scaling around AABB center, and rotation.
- Basic shelf packing into the 0–1 tile.
- AABB overlap candidate detection.

## Known limitations
- Island discovery compares triangle pairs (O(n²)); a hashed edge map is needed for large meshes.
- Packing does not rotate islands and does not guarantee optimal space use.
- Packing returns false when islands and padding do not fit; it does not rescale islands.
- Overlap detection is broad-phase AABB only and can produce false positives.
- This module is not yet wired into Assimp import, Qt UV editor, Vulkan buffers, or project serialization.
- Build and runtime verification remain to be done in a Windows toolchain.

## Next steps
1. Add the UV target and tests to the main application build.
2. Replace pairwise island discovery with an edge-key adjacency map.
3. Integrate xatlas for unwrap and packing.
4. Add exact triangle-level overlap tests.
5. Connect UV edits to GPU buffer updates and undo/redo.
