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

#include "vkpp/compute_pipeline.hpp"

namespace vkpp 
{

ptr<compute_pipeline> compute_pipeline::create(
  const ptr<pipeline_layout> &pipeline_layout,
  const VkComputePipelineCreateInfo &create_info) 
{
  auto ret = std::make_shared<compute_pipeline>();
  ret->m_pipeline_layout_ptr = pipeline_layout;

  VkComputePipelineCreateInfo new_info = create_info;
  new_info.layout = pipeline_layout->get_handle();

  if (vkCreateComputePipelines(
    pipeline_layout->get_device_ptr()->get_handle(),
    pipeline_layout->get_device_ptr()->get_pipeline_cache_handle(), 1, &new_info, nullptr,
    &ret->m_pipeline) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

ptr<compute_pipeline> compute_pipeline::create(
  const ptr<pipeline_layout> &pipeline_layout,
  const ptr<shader_module> &shader_module) 
{
  auto ret = std::make_shared<compute_pipeline>();
  ret->m_pipeline_layout_ptr = pipeline_layout;

  VkComputePipelineCreateInfo create_info = {};
  create_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  create_info.layout = pipeline_layout->get_handle();
  create_info.stage = shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_COMPUTE_BIT);

  if (vkCreateComputePipelines(
    pipeline_layout->get_device_ptr()->get_handle(),
    pipeline_layout->get_device_ptr()->get_pipeline_cache_handle(), 
    1, &create_info, nullptr,
    &ret->m_pipeline) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

ptr<compute_pipeline> compute_pipeline::create(
  const ptr<pipeline_layout> &pipeline_layout,
  const ptr<shader_module> &shader_module,
  VkSpecializationInfo *p_specialization_info) 
{
  ptr<compute_pipeline> ret = std::make_shared<compute_pipeline>();
  ret->m_pipeline_layout_ptr = pipeline_layout;

  VkComputePipelineCreateInfo create_info = {};
  create_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  create_info.layout = pipeline_layout->get_handle();
  create_info.stage = shader_module->get_pipeline_shader_stage_create_info(VK_SHADER_STAGE_COMPUTE_BIT, p_specialization_info);

  if (vkCreateComputePipelines(pipeline_layout->get_device_ptr()->get_handle(),
                               pipeline_layout->get_device_ptr()->get_pipeline_cache_handle(), 1, &create_info, nullptr,
                               &ret->m_pipeline) != VK_SUCCESS)
    return nullptr;
  return ret;
}


} // namespace vkpp