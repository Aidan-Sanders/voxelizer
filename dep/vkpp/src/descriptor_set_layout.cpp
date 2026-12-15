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

#include "vkpp/descriptor_set_layout.hpp"
#include <cstdio>

namespace vkpp {

ptr<descriptor_set_layout> descriptor_set_layout::create(
  const ptr<device> &device,
  const std::vector<VkDescriptorSetLayoutBinding> &bindings) 
{
  auto ret = std::make_shared<descriptor_set_layout>();
  ret->m_device_ptr = device;

  VkDescriptorSetLayoutCreateInfo info = {};
  info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  info.bindingCount = bindings.size();
  info.pBindings    = bindings.data();
  if (vkCreateDescriptorSetLayout(
    device->get_handle(), 
    &info, 
    nullptr, 
    &ret->m_descriptor_set_layout) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<descriptor_set_layout> descriptor_set_layout::create(
  const ptr<device> &device,
  const descriptor_binding_flag_group &binding_flags) 
{
  auto ret = std::make_shared<descriptor_set_layout>();
  ret->m_device_ptr = device;

  VkDescriptorSetLayoutBindingFlagsCreateInfo flags_info = {};
  flags_info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
  flags_info.bindingCount  = binding_flags.get_count();
  flags_info.pBindingFlags = binding_flags.get_flags_ptr();

  VkDescriptorSetLayoutCreateInfo info = {};
  info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  info.bindingCount = binding_flags.get_count();
  info.pBindings    = binding_flags.get_bindings_ptr();
  info.pNext        = &flags_info;
  if (vkCreateDescriptorSetLayout(
    device->get_handle(), 
    &info, 
    nullptr, 
    &ret->m_descriptor_set_layout) != VK_SUCCESS)
    return nullptr;

  return ret;
}

descriptor_set_layout::~descriptor_set_layout() 
{
  if (m_descriptor_set_layout)
    vkDestroyDescriptorSetLayout(m_device_ptr->get_handle(), m_descriptor_set_layout, nullptr);
}

descriptor_binding_flag_group::descriptor_binding_flag_group(
  const std::initializer_list<std::pair<
  VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags) 
{
  initialize(binding_flags);
}

descriptor_binding_flag_group::descriptor_binding_flag_group(
  const std::vector<std::pair<
    VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags) 
{
  initialize(binding_flags);
}

void descriptor_binding_flag_group::initialize(
  const std::vector<std::pair<
    VkDescriptorSetLayoutBinding, VkDescriptorBindingFlags>> &binding_flags) 
{
  m_bindings.clear();
  m_flags.clear();
  for (const auto &i : binding_flags) 
  {
    m_bindings.push_back(i.first);
    m_flags.push_back(i.second);
  }
}

} // namespace vkpp