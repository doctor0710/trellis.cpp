// Shared Vulkan device-capability helper used by decimate_qem_vk and deform_conv_vk.
// Ensures both modules agree on which devices are usable so that the same --gpu N
// index resolves to the same physical device regardless of which code path runs.
#pragma once

#include <vulkan/vulkan.h>

#include <vector>

// True iff `pd` has a compute queue, a device-local + a host-visible/coherent memory
// type, and 64-bit shader buffer atomics + shaderInt64 (required by the decimate
// propagate kernel). Fills the out-params on success.
bool device_usable(VkPhysicalDevice pd, uint32_t& qi_out, uint32_t& mt_dev_out,
                   uint32_t& mt_host_out, bool& has_ext_out);
