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

#include "vkpp/pipeline_layout.hpp"

namespace vkpp {

ptr<pipeline_layout> pipeline_layout::create(
  const ptr<device> &device,
  const std::vector<ptr<descriptor_set_layout>> &descriptor_layouts,
  const std::vector<VkPushConstantRange> &push_constant_ranges) 
{
  auto ret = std::make_shared<pipeline_layout>();
  ret->m_device_ptr = device;

  VkPipelineLayoutCreateInfo info = {};
  info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

  std::vector<VkDescriptorSetLayout> descriptor_layout_handles(descriptor_layouts.size());
  descriptor_layout_handles.resize(descriptor_layouts.size());
  for (size_t i = 0; i < descriptor_layouts.size(); ++i)
    descriptor_layout_handles[i] = descriptor_layouts[i]->get_handle();
  
  info.setLayoutCount         = descriptor_layouts.size();
  info.pSetLayouts            = descriptor_layout_handles.data();

  info.pushConstantRangeCount = push_constant_ranges.size();
  info.pPushConstantRanges    = push_constant_ranges.data();
  if (vkCreatePipelineLayout(
    device->get_handle(), 
    &info, 
    nullptr, 
    &ret->m_pipeline_layout) != VK_SUCCESS)
    return nullptr;

  return ret;
}

pipeline_layout::~pipeline_layout() 
{
  if (m_pipeline_layout)
    vkDestroyPipelineLayout(m_device_ptr->get_handle(), m_pipeline_layout, nullptr);
}

} // namespace vkpp