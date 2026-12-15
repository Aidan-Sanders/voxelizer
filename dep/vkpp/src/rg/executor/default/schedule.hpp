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

#ifndef VKPP_SCHEDULE_HPP
#define VKPP_SCHEDULE_HPP

#include "dependency.hpp"
#include "metadata.hpp"

#include <span>

namespace vkpp_rg_executor 
{

class schedule 
{
public:
  enum class barrier_type { k_local, k_int_validate, k_ext_input, k_ext_output };
  
  struct pass_barrier_t 
  {
    const resource_base *p_resource;
    std::vector<const input_base *> src_s, dst_s;
    barrier_type type;
  };

  struct subpass_barrier_t 
  {
    const image_base *p_attachment;
    const input_base *p_src, *p_dst;
  };

  struct pass_group_t 
  {
    std::vector<const pass_base *> subpasses;
    std::vector<subpass_barrier_t> subpass_deps;
    inline bool is_render_pass() const 
    { 
      return subpasses[0]->get_type() == pass_type::k_graphics; 
    }
  };

private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
    const metadata &meta;
  };

  std::vector<pass_group_t> m_pass_groups;
  std::vector<pass_barrier_t> m_pass_barriers;

  static auto &get_sched_info(const pass_base *p_pass) 
  { 
    return get_pass_info(p_pass).schedule; 
  }

  static auto &get_sched_info(const resource_base *p_resource) 
  { 
    return get_resource_info(p_resource).schedule; 
  }

  static barrier_type get_valid_barrier_type(
    const resource_base *p_valid_resource);

  static std::vector<std::size_t> merge_passes(const args_t &args);
  
  void make_pass_groups(const args_t &args, const std::vector<std::size_t> &merge_sizes);
  
  void push_wrw_barriers(const args_t &args, 
                         const resource_base *p_resource, 
                         const input_base *p_write,
                         std::span<const input_base *> reads, 
                         const input_base *p_next_write);
  
  void push_read_barrier(const args_t &args, 
                         const resource_base *p_resource, 
                         std::span<const input_base *const> src_s,
                         std::span<const input_base *const> dst_s);

  void push_write_barrier(const args_t &args, 
                          const resource_base *p_resource, 
                          const input_base *p_write,
                          const input_base *p_next_write);

  void make_barriers(const args_t &args);
  
  void make_output_barriers(const args_t &args);

  static void update_last_inputs(const resource_base *p_resource, 
                                 std::span<const input_base *const> accesses);

  static void update_first_inputs(const resource_base *p_resource, 
                                  std::span<const input_base *const> accesses);
  
  static void finalize_last_inputs(const schedule::args_t &args);

  void check_ext_read_only(const schedule::args_t &args);

public:
  static schedule create(const args_t &args);
  
  inline const auto &get_pass_groups() const { return m_pass_groups; }
  
  inline const auto &get_pass_barriers() const { return m_pass_barriers; }
  
  static std::size_t get_group_id(const pass_base *p_pass) 
  { 
    return get_sched_info(p_pass).group_id; 
  }
  
  static std::size_t get_subpass_id(const pass_base *p_pass) 
  { 
    return get_sched_info(p_pass).subpass_id; 
  }
  
  static uint32_t get_u32_subpass_id(const pass_base *p_pass) 
  { 
    return get_subpass_id(p_pass); 
  }
  
  static const auto &get_last_inputs(const resource_base *p_resource) 
  { 
    return get_sched_info(p_resource).last_inputs; 
  }
  
  static const auto &get_first_inputs(const resource_base *p_resource) 
  {
    return get_sched_info(p_resource).first_inputs;
  }
  
  static bool is_ext_read_only(const external_resource auto *p_ext_resource) 
  {
    return get_sched_info(p_ext_resource).ext_read_only;
  }

  static VkImageLayout get_last_vk_layout(const resource_base *p_resource) 
  {
    return usage_get_image_layout(get_last_inputs(p_resource)[0]->get_usage());
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_SCHEDULE_HPP