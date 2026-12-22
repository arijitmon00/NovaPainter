# UV editor CPU painting

The optional Qt desktop workspace now connects the UV editor to the existing CPU
brush sampler and paint-canvas rasterizer.

## User workflow

1. Build the optional Qt/Vulkan viewport configuration.
2. Launch `nova_viewport_demo`.
3. Choose **Brush** in the main toolbar.
4. Open the **Layers & Properties** dock and choose **+ Paint Layer**.
5. Adjust size, opacity, flow, hardness, and brush color.
6. Left-drag on the 0–1 UV tile. The editor converts the stroke to 1024 × 1024
   texture coordinates, samples brush dabs, rasterizes them into the active
   CPU paint canvas, and displays the resulting image in the UV editor.
7. Select another paint layer in the layer tree to switch the active canvas.

## Current implementation boundary

- Each new paint layer starts as a transparent 1024 × 1024 RGBA float canvas.
- Brush pressure is currently fixed at 1.0 because the UV widget does not yet
  receive tablet pressure.
- The active layer's pixel image is mirrored into the material stack's Base
  Color channel after a stroke.
- Painting is currently in UV-editor 2D space. It is not projected from the 3D
  viewport and does not rasterize across UV seams.
- The CPU preview is not a Vulkan texture. GPU upload, descriptor binding,
  texture sampling in the viewport shader, and synchronization are future work.
- Fill layers, masks, blend-mode controls, layer visibility, undo/redo, save/load,
  brush alpha textures, clone/smudge, and texture export are not implemented
  in this UI integration yet.

## Performance

The paint canvas now validates its full pixel buffer once per stroke rather
than once per dab. It also validates all dabs before changing pixels, so an
invalid later dab cannot leave a partially applied stroke. The rasterizer
currently uses integer pixel bounds and rejects dimensions that exceed its
supported integer coordinate range.
