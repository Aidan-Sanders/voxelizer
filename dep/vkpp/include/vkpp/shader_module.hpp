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

#ifndef VKPP_SHADER_MODULE_HPP
#define VKPP_SHADER_MODULE_HPP

#include "device_object_base.hpp"
#include "volk.h"
#include <memory>

namespace vkpp 
{

class shader_module : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkShaderModule m_shader_module{VK_NULL_HANDLE};
  VkShaderStageFlagBits m_stage;

  std::vector<uint32_t> m_specialization_data;
  std::vector<VkSpecializationMapEntry> m_specialization_entries;
  mutable VkSpecializationInfo m_specialization_info;

  /* 
  uint32_t spec_data[] = {m_tile_size, m_subgroup_size, m_shared_size};
  VkSpecializationMapEntry spec_entries[] = {
      {.constantID = 0, .offset = 0, .size = sizeof(uint32_t)},
      {.constantID = 1, .offset = sizeof(uint32_t), .size = sizeof(uint32_t)},
      {.constantID = 2, .offset = 2 * sizeof(uint32_t), .size = sizeof(uint32_t)},
  };
  VkSpecializationInfo spec_info = {3, spec_entries, sizeof(spec_data), spec_data}; 
  */

public:
  static ptr<shader_module> create(
    const ptr<device> &device, 
    const uint32_t *code, 
    uint32_t code_size
  );

  VkShaderStageFlagBits get_stage() const 
  { 
    return m_stage; 
  }
  
  VkShaderModule get_handle() const 
  { 
    return m_shader_module; 
  }

  template <typename T> 
  inline void add_specialization(
    uint32_t constant_id, T value
  ) {
    static_assert(sizeof(T) == sizeof(uint32_t));
    m_specialization_entries.push_back({
      .constantID = constant_id,
      .offset = uint32_t(m_specialization_data.size() * sizeof(uint32_t)),
      .size = sizeof(uint32_t)
    });
    m_specialization_data.push_back(*(const uint32_t *)(&value));
  }

  inline const VkSpecializationInfo *get_specialization_info_ptr() const 
  {
    m_specialization_info = {
      .mapEntryCount = (uint32_t)m_specialization_entries.size(),
      .pMapEntries = m_specialization_entries.data(),
      .dataSize = (uint32_t)m_specialization_data.size() * sizeof(uint32_t),
      .pData = m_specialization_data.data()
    };
    return m_specialization_data.empty() ? nullptr : &m_specialization_info;
  }

  const ptr<device> &get_device_ptr() const override 
  { 
    return m_device_ptr; 
  }

  VkPipelineShaderStageCreateInfo 
  get_pipeline_shader_stage_create_info(VkShaderStageFlagBits stage) const;
  
  VkPipelineShaderStageCreateInfo
	get_pipeline_shader_stage_create_info(VkShaderStageFlagBits stage,
	                                 VkSpecializationInfo *p_specialization_info) const;

  ~shader_module() override;
};

} // namespace vkpp

#endif // VKPP_SHADER_MODULE_HPP