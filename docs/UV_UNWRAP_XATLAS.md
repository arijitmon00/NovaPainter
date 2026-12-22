# Automatic UV Unwrapping — xatlas

## Adapter

The files src/uv/xatlas_unwrap.h and src/uv/xatlas_unwrap.cpp provide an
optional xatlas adapter. It accepts a contiguous 3D position array and
triangle index array, and returns:
- Normalized UV coordinates.
- Source vertex mapping for vertices split at UV seams.
- A generated triangle index buffer referencing the UV vertex stream.
- Atlas width, height, and chart count.

The xatlas source is pinned to upstream commit
f700c7790aaa030e794b52ba7791a05c085faf0c. Upstream provides the implementation
as source/xatlas/xatlas.cpp and source/xatlas/xatlas.h rather than a top-level
CMake project, so Nova Painter compiles that source into its own static target.

## Enable

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The first configure requires network access to download the pinned xatlas
revision. The default build remains dependency-free. When xatlas is enabled,
the suite also builds tests/xatlas_unwrap_tests.cpp. These checks use explicit
failure handling and remain active in Release builds.

## Current limitations

- The low-level adapter accepts one indexed mesh per call.
- Assimp scene import combines meshes and invokes the adapter once so the
  whole scene shares a single packed atlas.
- Generated UVs are not yet connected to painting, baking, texture export,
  project serialization, or a production material system.
- The optional target and its tests must pass the configured build before
  release use.
