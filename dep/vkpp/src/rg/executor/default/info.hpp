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

#ifndef VKPP_INFO_HPP
#define VKPP_INFO_HPP

#include <array>
#include <vkpp_rg/interface/render_graph.hpp>

#include "../hash.hpp"

namespace vkpp_rg_executor 
{

using namespace vkpp_rg::interface;
using namespace vkpp_rg::executor;

struct input_info_t 
{
  // Dependency
  struct 
  {
    friend class dependency;

    const pass_base *p_pass{};
    const resource_base *p_resource{};
  } dependency{};
};

struct pass_info_t 
{
  // Dependency
  struct 
  {
    friend class dependency;

  private:
    std::size_t topo_id{};
    std::vector<const input_base *> inputs;
  } dependency{};

  // Metadata
  struct 
  {
    friend class metadata;

  private:
    render_pass_area_t render_area;
  } metadata{};

  // Schedule
  struct 
  {
    friend class schedule;

  private:
    std::size_t group_id{}, subpass_id{};
  } schedule{};

  // VkDescriptor
  struct 
  {
    friend class vk_descriptor;

  private:
    std::unordered_map<
      descriptor_index_t, const input_base *,
      u32_pair_hash<descriptor_index_t, &descriptor_index_t::binding, 
        &descriptor_index_t::array_element>>
        bindings, ext_bindings;

    vkpp::ptr<vkpp::descriptor_set> vk_set;
    vkpp::ptr<vkpp::descriptor_set_layout> vk_layout;
  } vk_descriptor;

  // VkCommand
  struct 
  {
    friend class vk_command;

  private:
    bool update_pipeline{true};
    vkpp::ptr<vkpp::pipeline_base> vk_pipeline;
  } vk_command{};
};

class rg_memory_allocation;

struct resource_info_t 
{
  // Dependency
  struct {
    friend class dependency;

  private:
    std::size_t root_id{};
    const resource_base *p_root_resource{};
  } dependency{};

  // Metadata
  struct {
    friend class metadata;

  private:
    struct {
      VkImageType vk_type{};
      VkFormat vk_format{};
      VkImageUsageFlags vk_usages{};
    } image_alloc{};
    
    struct {
      bool mapped{false};
      VkBufferUsageFlags vk_usages{};
    } buffer_alloc;
    
    struct {
      sub_image_size size{};
      uint32_t base_layer{};
    } image_view{};
    
    struct {
      VkDeviceSize offset{}, size{};
    } buffer_view;
  } metadata{};

  // Schedule
  struct {
    friend class schedule;

  private:
    std::vector<const input_base *> first_inputs, last_inputs;
    bool ext_read_only{true};
  } schedule{};

  // VkAllocation
  struct {
    friend class vk_allocation;

  private:
    struct {
      vkpp::ptr<vkpp::image_base> vk_image{};
      vkpp::ptr<vkpp::image_view> vk_image_view{};
    } image{};
    
    struct {
      vkpp::ptr<vkpp::buffer_base> vk_buffer{};
      buffer_view_t buffer_view{};
      void *p_mapped{};
    } buffer{};

    VkMemoryRequirements vk_mem_reqs{};
    vkpp::ptr<rg_memory_allocation> vk_mem_alloc{};
    VkDeviceSize mem_offset{};
  } vk_allocation{};

  // VkRunner
  struct {
    friend class vk_runner;

  private:
    vkpp::ptr<vkpp::image_view> ext_image_view_cache{};
    buffer_view_t ext_buffer_view_cache{};
    bool ext_changed{};
  } vk_runner{};
};

inline pass_info_t &get_pass_info(const pass_base *p_pass) 
{ 
  return *p_pass->__get_p_executor_info<pass_info_t>(); 
}

inline input_info_t &get_input_info(const input_base *p_input) 
{ 
  return *p_input->__get_p_executor_info<input_info_t>();
}

inline resource_info_t &get_resource_info(const resource_base *p_resource) 
{
  return *p_resource->__get_p_executor_info<resource_info_t>();
}

} // namespace vkpp_rg_executor

#endif // VKPP_INFO_HPP