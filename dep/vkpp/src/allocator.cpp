/*
 * Copyright (c) 2023-2024 REFUGE STUDIOS PTY LTD. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are not permitted without the express permission of
 * Refuge Studios Pty Ltd.
 *
 * This software and associated documentation files (the "Software") may only
 * be used in connection with products or services provided by
 * Refuge Studios Pty Ltd. Unauthorized use, reproduction, or distribution of
 * this Software, or any portion of it, may result in severe civil and criminal
 * penalties and will be prosecuted to the maximum extent possible under law.
 *
 * THE SOFTWARE IS PROVIDED "AS IS," WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE BE LIABLE FOR ANY
 * CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT,
 * OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR
 * THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include <vkpp/allocator.hpp>

namespace vkpp 
{

VmaAllocator allocator::create_handle(
  const ptr<device> &device_ptr, 
  const VmaAllocatorCreateInfo &create_info) 
{
  VmaVulkanFunctions vk_funcs = 
  {
    /// Required when using VMA_DYNAMIC_VULKAN_FUNCTIONS.
    vkGetInstanceProcAddr,
    /// Required when using VMA_DYNAMIC_VULKAN_FUNCTIONS.
    vkGetDeviceProcAddr,
    vkGetPhysicalDeviceProperties,
    vkGetPhysicalDeviceMemoryProperties,
    vkAllocateMemory,
    vkFreeMemory,
    vkMapMemory,
    vkUnmapMemory,
    vkFlushMappedMemoryRanges,
    vkInvalidateMappedMemoryRanges,
    vkBindBufferMemory,
    vkBindImageMemory,
    vkGetBufferMemoryRequirements,
    vkGetImageMemoryRequirements,
    vkCreateBuffer,
    vkDestroyBuffer,
    vkCreateImage,
    vkDestroyImage,
    vkCmdCopyBuffer,
#if VMA_DEDICATED_ALLOCATION || VMA_VULKAN_VERSION >= 1001000
    /// Fetch "vkGetBufferMemoryRequirements2" on Vulkan >= 1.1, fetch "vkGetBufferMemoryRequirements2KHR" when
    /// using
    /// VK_KHR_dedicated_allocation extension.
    vkGetBufferMemoryRequirements2KHR,
    /// Fetch "vkGetImageMemoryRequirements 2" on Vulkan >= 1.1, fetch "vkGetImageMemoryRequirements2KHR" when using
    /// VK_KHR_dedicated_allocation extension.
    vkGetImageMemoryRequirements2KHR,
#endif
#if VMA_BIND_MEMORY2 || VMA_VULKAN_VERSION >= 1001000
    /// Fetch "vkBindBufferMemory2" on Vulkan >= 1.1, fetch "vkBindBufferMemory2KHR" when using VK_KHR_bind_memory2
    /// extension.
    vkBindBufferMemory2KHR,
    /// Fetch "vkBindImageMemory2" on Vulkan >= 1.1, fetch "vkBindImageMemory2KHR" when using VK_KHR_bind_memory2
    /// extension.
    vkBindImageMemory2KHR,
#endif
#if VMA_MEMORY_BUDGET || VMA_VULKAN_VERSION >= 1001000
    vkGetPhysicalDeviceMemoryProperties2KHR,
#endif
#if VMA_VULKAN_VERSION >= 1003000
    /// Fetch from "vkGetDeviceBufferMemoryRequirements" on Vulkan >= 1.3, but you can also fetch it from
    /// "vkGetDeviceBufferMemoryRequirementsKHR" if you enabled extension VK_KHR_maintenance4.
    vkGetDeviceBufferMemoryRequirements,
    /// Fetch from "vkGetDeviceImageMemoryRequirements" on Vulkan >= 1.3, but you can also fetch it from
    /// "vkGetDeviceImageMemoryRequirementsKHR" if you enabled extension VK_KHR_maintenance4.
    vkGetDeviceImageMemoryRequirements,
#endif
  };

  VmaAllocatorCreateInfo new_create_info = create_info;
  new_create_info.instance = device_ptr->get_physical_device_ptr()->get_instance_ptr()->get_handle();
  new_create_info.device = device_ptr->get_handle();
  new_create_info.physicalDevice = device_ptr->get_physical_device_ptr()->get_handle();
  new_create_info.pVulkanFunctions = &vk_funcs;
  new_create_info.vulkanApiVersion = VK_API_VERSION_1_3;

  VmaAllocator allocator = VK_NULL_HANDLE;
  if (vmaCreateAllocator(&new_create_info, &allocator) != VK_SUCCESS)
    return VK_NULL_HANDLE;
 
  return allocator;
}

ptr<allocator> allocator::create(
  const ptr<device> &device_ptr, 
  const VmaAllocatorCreateInfo &create_info) 
{
  VmaAllocator alloc= create_handle(device_ptr, create_info);
  if (alloc == VK_NULL_HANDLE)
    return nullptr;

  auto ret = vkpp::make_ptr<allocator>();
  ret->m_allocator = alloc;
  ret->m_device_ptr = device_ptr;
  return ret;
}

allocator::~allocator() 
{
  if (m_allocator != VK_NULL_HANDLE)
    vmaDestroyAllocator(m_allocator);
}

} // namespace vkpp