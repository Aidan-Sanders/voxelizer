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

#include "vkpp/shader_module.hpp"

namespace vkpp {

ptr<shader_module> shader_module::create(
  const ptr<device> &device, 
  const uint32_t *code, 
  uint32_t code_size) 
{
  auto ret = std::make_shared<shader_module>();
  ret->m_device_ptr = device;

  VkShaderModuleCreateInfo info = {};
  info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  info.pCode = code;
  info.codeSize = code_size;
  if (vkCreateShaderModule(
    device->get_handle(), &info, nullptr, 
    &ret->m_shader_module) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

shader_module::~shader_module() 
{
  if (m_shader_module)
    vkDestroyShaderModule(
      m_device_ptr->get_handle(), 
      m_shader_module, nullptr);
}

VkPipelineShaderStageCreateInfo shader_module::get_pipeline_shader_stage_create_info(
  VkShaderStageFlagBits stage) const 
{
  VkPipelineShaderStageCreateInfo ret = {};
  ret.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  ret.stage = stage;
  ret.module = m_shader_module;
  ret.pName = "main";
  ret.pSpecializationInfo = get_specialization_info_ptr();
  return ret;
}


VkPipelineShaderStageCreateInfo
shader_module::get_pipeline_shader_stage_create_info(
  VkShaderStageFlagBits stage,
  VkSpecializationInfo *p_specialization_info) const 
{
  VkPipelineShaderStageCreateInfo ret = {};
  ret.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  ret.stage = stage;
  ret.module = m_shader_module;
  ret.pName = "main";
  ret.pSpecializationInfo = p_specialization_info;
  return ret;
}

} // namespace vkpp