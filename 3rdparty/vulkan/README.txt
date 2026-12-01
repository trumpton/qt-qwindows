Vulkan headers for the Qt Windows platform plugin build.

These are the Khronos Vulkan headers, version 1.3.275 (VK_HEADER_VERSION 275): vulkan.h, vulkan_core.h,
vulkan_win32.h and the other vulkan_*.h, vk_platform.h, vk_icd.h and vk_layer.h files, and the vk_video folder
that vulkan_core.h includes. They are copied unchanged from the Vulkan headers package (KhronosGroup/Vulkan-Headers,
Debian package libvulkan-dev).

Copyright The Khronos Group Inc. Licensed under the Apache License 2.0; see LICENSE-Apache-2.0.txt.

The plugin includes them as <vulkan/vulkan_core.h>, so no Vulkan SDK needs to be installed to build it.
