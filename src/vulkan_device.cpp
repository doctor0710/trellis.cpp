#include "vulkan_device.h"

#include <cstring>

bool device_usable(VkPhysicalDevice pd, uint32_t& qi_out, uint32_t& mt_dev_out,
                   uint32_t& mt_host_out, bool& has_ext_out) {
    uint32_t qn = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, nullptr);
    std::vector<VkQueueFamilyProperties> qf(qn);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qf.data());
    uint32_t qi = UINT32_MAX;
    for (uint32_t i = 0; i < qn; ++i)
        if (qf[i].queueFlags & VK_QUEUE_COMPUTE_BIT) { qi = i; break; }
    if (qi == UINT32_MAX) return false;

    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    uint32_t mt_dev = UINT32_MAX, mt_host = UINT32_MAX;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        VkMemoryPropertyFlags f = mp.memoryTypes[i].propertyFlags;
        if (mt_dev == UINT32_MAX && (f & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) mt_dev = i;
        if (mt_host == UINT32_MAX &&
            (f & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) &&
            (f & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) mt_host = i;
    }
    if (mt_dev == UINT32_MAX || mt_host == UINT32_MAX) return false;

    // 64-bit atomics: shaderBufferInt64Atomics for atomicMin(prop[...]) and shaderInt64 for the
    // uint64_t arithmetic the shader packs cost|id with.
    VkPhysicalDeviceShaderAtomicInt64Features a64{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &a64;
    vkGetPhysicalDeviceFeatures2(pd, &f2);
    if (!a64.shaderBufferInt64Atomics || !f2.features.shaderInt64) return false;

    // The atomics feature is promoted to Vulkan 1.2 core, but enabling the extension by name when
    // the driver advertises it keeps older loaders happy; skip it if not listed.
    bool has_ext = false;
    uint32_t en = 0;
    if (vkEnumerateDeviceExtensionProperties(pd, nullptr, &en, nullptr) == VK_SUCCESS && en) {
        std::vector<VkExtensionProperties> exts(en);
        vkEnumerateDeviceExtensionProperties(pd, nullptr, &en, exts.data());
        for (auto& e : exts)
            if (std::strcmp(e.extensionName, VK_KHR_SHADER_ATOMIC_INT64_EXTENSION_NAME) == 0) { has_ext = true; break; }
    }

    qi_out = qi; mt_dev_out = mt_dev; mt_host_out = mt_host; has_ext_out = has_ext;
    return true;
}
