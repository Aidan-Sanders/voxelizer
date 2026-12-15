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

#include "vkpp/descriptor_pool.hpp"

namespace vkpp 
{
  
ptr<descriptor_pool> descriptor_pool::create(
  const ptr<device> &device,
  const VkDescriptorPoolCreateInfo &create_info) 
{
  auto ret = std::make_shared<descriptor_pool>();
  ret->m_device_ptr = device;
  if (vkCreateDescriptorPool(device->get_handle(), &create_info, nullptr, &ret->m_descriptor_pool) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

descriptor_pool::~descriptor_pool() 
{
  if (m_descriptor_pool)
    vkDestroyDescriptorPool(m_device_ptr->get_handle(), m_descriptor_pool, nullptr);
}

ptr<descriptor_pool> descriptor_pool::create(
  const ptr<device> &device, uint32_t max_sets,
  const std::vector<VkDescriptorPoolSize> &sizes) 
{
  VkDescriptorPoolCreateInfo create_info = {};
  create_info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  create_info.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
  create_info.maxSets       = max_sets;
  create_info.poolSizeCount = sizes.size();
  create_info.pPoolSizes    = sizes.data();
  return create(device, create_info);
}

} // namespace vkpp 