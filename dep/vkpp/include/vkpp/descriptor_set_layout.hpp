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

#ifndef VKPP_DESCRIPTOR_SET_LAYOUT_HPP
#define VKPP_DESCRIPTOR_SET_LAYOUT_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <memory>

namespace vkpp {

class descriptor_binding_flag_group;

class descriptor_set_layout : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkDescriptorSetLayout m_descriptor_set_layout{VK_NULL_HANDLE};

public:
  static ptr<descriptor_set_layout> create(
    const ptr<device> &device, 
    const std::vector<VkDescriptorSetLayoutBinding> &bindings);
  
  static ptr<descriptor_set_layout> create(
    const ptr<device> &device, 
    const descriptor_binding_flag_group &binding_flags);

  VkDescriptorSetLayout get_handle() const { return m_descriptor_set_layout; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; }

  ~descriptor_set_layout() override;
};

class descriptor_binding_flag_group 
{
private:
  std::vector<VkDescriptorSetLayoutBinding> m_bindings;
  std::vector<VkDescriptorBindingFlags> m_flags;

public:
  descriptor_binding_flag_group() = default;

  descriptor_binding_flag_group(
    const std::initializer_list<std::pair<
      VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags);

  explicit descriptor_binding_flag_group(
      const std::vector<std::pair<
        VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags);

  void initialize(const std::vector<std::pair<
    VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags);

  uint32_t get_count() const { return m_bindings.size(); }

  const VkDescriptorSetLayoutBinding *get_bindings_ptr() const { return m_bindings.data(); }

  const VkDescriptorBindingFlags *get_flags_ptr() const { return m_flags.data(); }
};

} // namespace vkpp

#endif // VKPP_DESCRIPTOR_SET_LAYOUT_HPP
