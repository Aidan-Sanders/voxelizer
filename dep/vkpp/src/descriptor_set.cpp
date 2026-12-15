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

#include "vkpp/descriptor_set.hpp"

namespace vkpp {

ptr<descriptor_set> descriptor_set::create(
  const ptr<descriptor_pool> &descriptor_pool,
  const ptr<descriptor_set_layout> &descriptor_set_layout) 
{
  auto ret = std::make_shared<descriptor_set>();
  ret->m_descriptor_pool_ptr = descriptor_pool;
  ret->m_descriptor_set_layout_ptr = descriptor_set_layout;

  VkDescriptorSetAllocateInfo alloc_info = {};
  alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  alloc_info.descriptorPool = descriptor_pool->get_handle();
  alloc_info.descriptorSetCount = 1;
  
  VkDescriptorSetLayout layout = descriptor_set_layout->get_handle();
  alloc_info.pSetLayouts = &layout;
  if (vkAllocateDescriptorSets(
    descriptor_pool->get_device_ptr()->get_handle(), 
    &alloc_info, 
    &ret->m_descriptor_set) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

std::vector<ptr<descriptor_set>> descriptor_set::create_multiple(
  const ptr<descriptor_pool> &descriptor_pool,
  const std::vector<ptr<descriptor_set_layout>> &descriptor_set_layouts) 
{
  uint32_t count = descriptor_set_layouts.size();

  VkDescriptorSetAllocateInfo alloc_info = {};
  alloc_info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  alloc_info.descriptorPool     = descriptor_pool->get_handle();
  alloc_info.descriptorSetCount = count;
  
  std::vector<VkDescriptorSetLayout> layouts(count);
  for (uint32_t i = 0; i < count; ++i)
    layouts[i] = descriptor_set_layouts[i]->get_handle();

  alloc_info.pSetLayouts = layouts.data();

  std::vector<VkDescriptorSet> handles(count);
  if (vkAllocateDescriptorSets(
    descriptor_pool->get_device_ptr()->get_handle(), 
    &alloc_info, 
    handles.data()) != VK_SUCCESS)
    return {};

  std::vector<ptr<descriptor_set>> ret(count);
  for (uint32_t i = 0; i < count; ++i) 
  {
    auto ptr = std::make_shared<descriptor_set>();
    ptr->m_descriptor_pool_ptr       = descriptor_pool;
    ptr->m_descriptor_set_layout_ptr = descriptor_set_layouts[i];
    ptr->m_descriptor_set            = handles[i];
    ret[i]                           = ptr;
  }
  return ret;
}

void descriptor_set::update_uniform_buffer(
  const ptr<buffer_base> &buffer, 
  uint32_t binding, 
  uint32_t array_element,
  VkDeviceSize offset, 
  VkDeviceSize range) const 
{
  VkDescriptorBufferInfo info = {};
  info.buffer = buffer->get_handle();
  info.range  = range;
  info.offset = offset;

  VkWriteDescriptorSet write = {};
  write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet          = m_descriptor_set;
  write.dstBinding      = binding;
  write.dstArrayElement = array_element;
  write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  write.descriptorCount = 1;
  write.pBufferInfo     = &info;
  vkUpdateDescriptorSets(get_device_ptr()->get_handle(), 1, &write, 0, nullptr);
}

void descriptor_set::update_storage_buffer(
  const ptr<buffer_base> &buffer, 
  uint32_t binding, 
  uint32_t array_element,
  VkDeviceSize offset, 
  VkDeviceSize range) const 
{
  VkDescriptorBufferInfo info = {};
  info.buffer = buffer->get_handle();
  info.range  = range;
  info.offset = offset;

  VkWriteDescriptorSet write = {};
  write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet          = m_descriptor_set;
  write.dstBinding      = binding;
  write.dstArrayElement = array_element;
  write.descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  write.descriptorCount = 1;
  write.pBufferInfo     = &info;
  vkUpdateDescriptorSets(get_device_ptr()->get_handle(), 1, &write, 0, nullptr);
}

void descriptor_set::update_combined_image_sampler(
  const ptr<sampler> &sampler, 
  const ptr<image_view> &image_view,
  uint32_t binding, 
  uint32_t array_element) const 
{
  VkDescriptorImageInfo info = {};
  info.imageView   = image_view->get_handle();
  info.sampler     = sampler->get_handle();
  info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

  VkWriteDescriptorSet write = {};
  write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet          = m_descriptor_set;
  write.dstBinding      = binding;
  write.dstArrayElement = array_element;
  write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  write.descriptorCount = 1;
  write.pImageInfo      = &info;
  vkUpdateDescriptorSets(get_device_ptr()->get_handle(), 1, &write, 0, nullptr);
}

void descriptor_set::update_input_attachment(
  const ptr<image_view> &image_view, 
  uint32_t binding,
  uint32_t array_element) const 
{
  VkDescriptorImageInfo info = {};
  info.imageView   = image_view->get_handle();
  info.sampler     = VK_NULL_HANDLE;
  info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

  VkWriteDescriptorSet write = {};
  write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet          = m_descriptor_set;
  write.dstBinding      = binding;
  write.dstArrayElement = array_element;
  write.descriptorType  = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
  write.descriptorCount = 1;
  write.pImageInfo      = &info;
  vkUpdateDescriptorSets(get_device_ptr()->get_handle(), 1, &write, 0, nullptr);
}

void descriptor_set::update_storage_image(
  const ptr<image_view> &image_view, 
  uint32_t binding,
  uint32_t array_element) const 
{
  VkDescriptorImageInfo info = {};
  info.imageView   = image_view->get_handle();
  info.imageLayout = VK_IMAGE_LAYOUT_GENERAL;

  VkWriteDescriptorSet write = {};
  write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  write.dstSet          = m_descriptor_set;
  write.dstBinding      = binding;
  write.dstArrayElement = array_element;
  write.descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
  write.descriptorCount = 1;
  write.pImageInfo      = &info;
  vkUpdateDescriptorSets(get_device_ptr()->get_handle(), 1, &write, 0, nullptr);
}

descriptor_set::~descriptor_set() 
{
  if (m_descriptor_set)
    vkFreeDescriptorSets(
      m_descriptor_pool_ptr->get_device_ptr()->get_handle(), 
      m_descriptor_pool_ptr->get_handle(), 1,
      &m_descriptor_set);
}

} // namespace vkpp