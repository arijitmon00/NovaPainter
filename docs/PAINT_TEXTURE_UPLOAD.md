# Paint texture upload snapshot

The painting core stores canvas channels as normalized floating-point RGBA. Vulkan sampled images commonly use an 8-bit normalized format for the first interactive viewport path. `make_texture_upload` converts a canvas into a tightly packed, top-to-bottom RGBA8 byte snapshot.

## Contract

- Preserves canvas width and height.
- Emits four bytes per pixel in R, G, B, A order.
- Clamps finite float channels to 0–1 and rounds to the nearest 8-bit value.
- Rejects invalid canvases and non-finite channels.
- Builds a temporary result and only replaces the caller's output on success.
- Does not own Vulkan objects, allocate GPU memory, perform image-layout transitions, or submit a command buffer.

## Next Vulkan integration step

The QVulkanWindow renderer must consume this snapshot inside its renderer lifecycle, create a sampled `VkImage`, upload through a host-visible staging buffer, transition the image to shader-read layout, and bind it through a descriptor set. The current viewport does not yet sample this texture. A later change must also provide UV coordinates in `ViewportVertex` and keep descriptor/image lifetime synchronized with QVulkanWindow frame completion and device teardown.
