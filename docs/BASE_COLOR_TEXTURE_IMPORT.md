# Base Color texture import — CPU stage

Nova Painter now has a Qt image-decoding module for Base Color texture assets.

## Supported input

Formats supported by the installed Qt image plugins, commonly PNG, JPG/JPEG, BMP, GIF (first frame), and TIFF where the Qt image plugin is present. The loader applies EXIF orientation, converts pixels to tightly packed RGBA8, and preserves alpha.

## Limits and behavior

- Maximum accepted source dimension: 32768 × 32768.
- Default output limit: 8192 pixels on the longest side.
- Larger images are proportionally downscaled with smooth filtering.
- The CPU result contains the decoded QImage, width, height, absolute source path, and tightly packed RGBA8 bytes.

## Current limitation

This is the texture asset decode/import stage only. It does **not yet upload the image to a Vulkan VkImage, create a sampler/descriptor set, or sample it in the 3D viewport**. The current viewport therefore continues to use its constant material base color. The GPU texture path is the next implementation step; this commit must not be described as completed 3D texture painting or viewport texture display.
