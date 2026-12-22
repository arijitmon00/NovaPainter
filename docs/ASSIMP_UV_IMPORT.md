# Assimp import → automatic UV generation

This phase adds an optional adapter for converting one Assimp `aiMesh` into xatlas input and returning the generated UV vertex stream.

## Enable

Install an Assimp package that exports a CMake config package, then configure:

```powershell
cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_WITH_ASSIMP=ON -DNOVA_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The xatlas dependency is fetched by CMake; Assimp is found from the local package installation. The default build remains dependency-free.

## Adapter contract

`generate_uvs_for_assimp_mesh(const aiMesh&, options)`:
- Requires a mesh with positions and triangle faces.
- For non-triangle faces, returns an error. The Assimp importer should use `aiProcess_Triangulate`.
- Returns a new vertex stream because xatlas may duplicate vertices at chart seams.
- `source_vertex_indices[i]` maps each generated UV vertex back to its original Assimp vertex.
- `indices` references the generated UV vertex stream, not the original Assimp vertex stream.

## Integration note

Do not replace the original Assimp mesh vertex/index buffers with the returned UV stream without also remapping every per-vertex attribute. Normals, tangents, colors, skin weights, and other attributes must be copied using `source_vertex_indices`. This adapter intentionally does not modify the source mesh or handle materials, scene nodes, skinning, or animation.

## Verification status

The adapter and build option are source changes only. Compilation and runtime tests with Assimp + xatlas must be run on a machine with those dependencies available.
