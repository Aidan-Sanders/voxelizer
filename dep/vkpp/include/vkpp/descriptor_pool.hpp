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

#ifndef VKPP_DESCRIPTOR_POOL_HPP
#define VKPP_DESCRIPTOR_POOL_HPP

#include "device_object_base.hpp"
#include <memory>

namespace vkpp {

// Vulkan Descriptor Pool Wrapper
class descriptor_pool : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkDescriptorPool m_descriptor_pool{VK_NULL_HANDLE};

public:
  // Create a descriptor pool with specified device and create info
  static ptr<descriptor_pool> create(
    const ptr<device> &device, 
    const VkDescriptorPoolCreateInfo &create_info);

  // Create a descriptor pool with specified device, max sets, and pool sizes
  static ptr<descriptor_pool> create(
    const ptr<device> &device, 
    uint32_t max_sets,
    const std::vector<VkDescriptorPoolSize> &sizes);

  // Get the Vulkan descriptor pool handle
  VkDescriptorPool get_handle() const { return m_descriptor_pool; }

  // Get the pointer to the associated Vulkan device
  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  // Virtual destructor for proper cleanup
  ~descriptor_pool() override;
};

} // namespace vkpp

#endif // VKPP_DESCRIPTOR_POOL_HPP
