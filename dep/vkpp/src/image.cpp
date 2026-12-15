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

#include "vkpp/image.hpp"
#include <set>

namespace vkpp {
  
ptr<image> image::create(
  const ptr<device> &device, 
  const VkImageCreateInfo &create_info,
  VmaAllocationCreateFlags allocation_flags, 
  VmaMemoryUsage memory_usage,
  const std::vector<ptr<queue>> &access_queues) 
{
  auto ret = std::make_shared<image>();
  ret->m_device_ptr   = device;

  ret->m_usage        = create_info.usage;
  ret->m_extent       = create_info.extent;
  ret->m_type         = create_info.imageType;
  ret->m_format       = create_info.format;
  ret->m_mip_levels   = create_info.mipLevels;
  ret->m_array_layers = create_info.arrayLayers;

  std::set<uint32_t> queue_family_set;
  for (auto &i : access_queues)
    queue_family_set.insert(i->get_family_index());
  std::vector<uint32_t> queue_families{queue_family_set.begin(), queue_family_set.end()};

  VkImageCreateInfo new_info{create_info};
  if (queue_families.size() <= 1) 
  {
    new_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  } 
  else 
  {
    new_info.sharingMode           = VK_SHARING_MODE_CONCURRENT;
    new_info.queueFamilyIndexCount = queue_families.size();
    new_info.pQueueFamilyIndices   = queue_families.data();
  }

  VmaAllocationCreateInfo alloc_info = {};
  alloc_info.flags = allocation_flags;
  alloc_info.usage = memory_usage;
  
  if (vmaCreateImage(
    device->get_allocator_handle(), 
    &new_info, 
    &alloc_info, 
    &ret->m_image, 
    &ret->m_allocation, nullptr) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<image> image::create_texture_2d(
  const ptr<device> &device, 
  const VkExtent2D &size, 
  uint32_t mip_level,
  VkFormat format, 
  VkImageUsageFlags usage,
  const std::vector<ptr<queue>> &access_queue) 
{
  VkImageCreateInfo create_info = {};
  create_info.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  create_info.imageType     = VK_IMAGE_TYPE_2D;
  create_info.extent        = {size.width, size.height, 1};
  create_info.mipLevels     = mip_level;
  create_info.arrayLayers   = 1;
  create_info.format        = format;
  create_info.tiling        = VK_IMAGE_TILING_OPTIMAL;
  create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  create_info.usage         = usage;
  create_info.samples       = VK_SAMPLE_COUNT_1_BIT;
  return create(device, create_info, 0, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, access_queue);
}

ptr<image> image::create_texture_3d(
  const ptr<device> &device, 
  const VkExtent3D &size, 
  uint32_t mip_level,
  VkFormat format, 
  VkImageUsageFlags usage,
  const std::vector<ptr<queue>> &access_queue) 
{
  VkImageCreateInfo create_info = {};
  create_info.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  create_info.imageType     = VK_IMAGE_TYPE_3D;
  create_info.extent        = size;
  create_info.mipLevels     = mip_level;
  create_info.arrayLayers   = 1;
  create_info.format        = format;
  create_info.tiling        = VK_IMAGE_TILING_OPTIMAL;
  create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  create_info.usage         = usage;
  create_info.samples       = VK_SAMPLE_COUNT_1_BIT;
  return create(device, create_info, 0,VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, access_queue);
}

ptr<image> image::create_texture_2d_array(
  const ptr<device> &device, 
  const VkExtent2D &size, 
  uint32_t array_layer,
  uint32_t mip_level, 
  VkFormat format, 
  VkImageUsageFlags usage,
  const std::vector<ptr<queue>> &access_queue) 
{
  VkImageCreateInfo create_info = {};
  create_info.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  create_info.imageType     = VK_IMAGE_TYPE_2D;
  create_info.extent        = {size.width, size.height, 1};
  create_info.mipLevels     = mip_level;
  create_info.arrayLayers   = array_layer;
  create_info.format        = format;
  create_info.tiling        = VK_IMAGE_TILING_OPTIMAL;
  create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  create_info.usage         = usage;
  create_info.samples       = VK_SAMPLE_COUNT_1_BIT;
  return create(device, create_info, 0, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, access_queue);
}

image::~image() 
{
  if (m_image)
    vmaDestroyImage(m_device_ptr->get_allocator_handle(), m_image, m_allocation);
}

} // namespace vkpp