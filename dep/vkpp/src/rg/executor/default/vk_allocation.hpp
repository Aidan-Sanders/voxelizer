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

#pragma once

#ifndef VKPP_RG_EXE_DEF_ALLOCATOR_HPP
#define VKPP_RG_EXE_DEF_ALLOCATOR_HPP

#include "metadata.hpp"

#include <vkpp/device.hpp>

namespace vkpp_rg_executor 
{

class vk_allocation 
{
private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
    const metadata &meta;
  };

  vkpp::ptr<vkpp::device> m_device_ptr;

  relation m_resource_alias_relation;

  static auto &get_vk_alloc(
    const resource_base *p_resource) 
  { 
    return get_resource_info(p_resource).vk_allocation; 
  }

  void init_alias_relation(const args_t &args);
  
  void create_vk_resources(const args_t &args);
  
  static std::tuple<VkDeviceSize, uint32_t> 
    fetch_memory_requirements(std::ranges::input_range auto &&resources);
  
  void alloc_naive(std::ranges::input_range auto &&resources, 
                   const VmaAllocationCreateInfo &create_info);
  
  void alloc_optimal(const args_t &args, 
                     std::ranges::input_range auto &&resources,
                     const VmaAllocationCreateInfo &create_info);
  
  void create_vk_allocations(const args_t &args);
  
  void bind_vk_resources(const args_t &args);
  
  void create_resource_views(const args_t &args);

public:
  static vk_allocation create(const vkpp::ptr<vkpp::device> &device_ptr, 
                              const args_t &args);

  // Resource Alias Relationship
  inline bool is_aliased(const resource_base *p_l, const resource_base *p_r) const 
  {
    return m_resource_alias_relation.get(dependency::get_resource_root_id(p_l), 
                                         dependency::get_resource_root_id(p_r));
  }

  static const vkpp::ptr<vkpp::image_view> &get_vk_image_view(
    const internal_image auto *p_image) 
  {
    return get_vk_alloc(p_image).image.vk_image_view;
  }

  static const buffer_view_t &get_buffer_view(const internal_buffer auto *p_buffer) 
  {
    return get_vk_alloc(p_buffer).buffer.buffer_view;
  }

  static void *get_mapped_data(const internal_buffer auto *p_buffer) 
  { 
    return get_vk_alloc(p_buffer).buffer.p_mapped; 
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_RG_EXE_DEF_ALLOCATOR_HPP