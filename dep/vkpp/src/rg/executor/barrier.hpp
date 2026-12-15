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

#ifndef VKPP_RG_EXE_BARRIER_HPP
#define VKPP_RG_EXE_BARRIER_HPP

#include "vk_helper.hpp"
#include <vkpp_rg/interface/input.hpp>
#include <vkpp_rg/interface/usage.hpp>

namespace vkpp_rg::executor 
{

struct barrier_cmd_t 
{
  const interface::resource_base *p_resource;
  VkPipelineStageFlags2 src_stage_mask;
  VkPipelineStageFlags2 dst_stage_mask;
  VkAccessFlags2 src_access_mask;
  VkAccessFlags2 dst_access_mask;
  VkImageLayout old_layout;
  VkImageLayout new_layout;
};

struct barrier_t 
{
  VkPipelineStageFlags2 src_stage_mask;
  VkPipelineStageFlags2 dst_stage_mask;
  VkAccessFlags2 src_access_mask;
  VkAccessFlags2 dst_access_mask;
  VkImageLayout old_layout;
  VkImageLayout new_layout;
};

inline static void set_vk_layout(VkImageLayout *p_dst, VkImageLayout src) 
{
  assert(*p_dst == VK_IMAGE_LAYOUT_UNDEFINED 
      || src == VK_IMAGE_LAYOUT_UNDEFINED 
      || *p_dst == src);

  if (*p_dst == VK_IMAGE_LAYOUT_UNDEFINED)
    *p_dst = src;
}

struct state_t 
{
  VkPipelineStageFlags2 stage_mask{};
  VkAccessFlags2 access_mask{};
  VkImageLayout layout{VK_IMAGE_LAYOUT_UNDEFINED};

  inline state_t &operator|=(const state_t &r) 
  {
    stage_mask |= r.stage_mask;
    access_mask |= r.access_mask;
    set_vk_layout(&layout, r.layout);
    return *this;
  }

  inline state_t operator|(const state_t &r) const 
  {
    state_t l = *this;
    l |= r;
    return l;
  }
};

inline static state_t get_src_state(const interface::input_base *p_src) 
{
  return {
    .stage_mask = p_src->get_pipeline_stages(),
    .access_mask = interface::usage_get_write_access_flags(p_src->get_usage()),
    .layout = interface::usage_get_image_layout(p_src->get_usage())
  };
}

inline static state_t get_src_state(std::ranges::input_range auto src_s) 
{
  state_t state = {};
  for (const interface::input_base *p_src : src_s)
    state |= get_src_state(p_src);
  return state;
}

inline static state_t get_validate_src_state(std::ranges::input_range auto src_s) 
{
  state_t state = {};
  for (const interface::input_base *p_src : src_s)
    state |= {.stage_mask = p_src->get_pipeline_stages()};
  return state;
}

inline static state_t get_dst_state(const interface::input_base *p_dst) 
{
  return {
    .stage_mask = p_dst->get_pipeline_stages(),
    .access_mask = interface::usage_get_access_flags(p_dst->get_usage()),
    .layout = interface::usage_get_image_layout(p_dst->get_usage())
  };
}

inline static state_t get_dst_state(std::ranges::input_range auto dst_s) 
{
  state_t state = {};
  for (const interface::input_base *p_dst : dst_s)
    state |= get_dst_state(p_dst);
  return state;
}

template <typename _t> 
inline static void add_src_barrier(_t *p_barrier, const state_t &state) 
{
  p_barrier->src_access_mask |= state.access_mask;
  p_barrier->src_stage_mask |= state.stage_mask;
  if constexpr (requires(_t t) { t.old_layout; })
    set_vk_layout(&p_barrier->old_layout, state.layout);
}

template <typename _t> 
inline static void add_dst_barrier(_t *p_barrier, const state_t &state) 
{
  p_barrier->dst_access_mask |= state.access_mask;
  p_barrier->dst_stage_mask |= state.stage_mask;
  if constexpr (requires(_t t) { t.new_layout; })
    set_vk_layout(&p_barrier->new_layout, state.layout);
}

template <typename _t> 
inline static void add_barrier(_t *p_barrier, const state_t &src_state, 
                               const state_t &dst_state) 
{
  add_src_barrier(p_barrier, src_state);
  add_dst_barrier(p_barrier, dst_state);
}

template <typename _t> 
inline static bool is_valid_barrier(const _t &barrier) 
{
  bool layout_transition = false;
  if constexpr (requires(_t t)
  {
    t.old_layout;
    t.new_layout;
  })
  layout_transition = barrier.old_layout != barrier.new_layout 
                   && barrier.new_layout != VK_IMAGE_LAYOUT_UNDEFINED;

  return (barrier.src_stage_mask | barrier.src_access_mask) 
      && (barrier.dst_stage_mask | barrier.dst_access_mask) 
      || layout_transition;
}

template <typename _src_t, typename _dst_t> 
inline static void copy_barrier(const _src_t &src, _dst_t *p_dst) 
{
  p_dst->src_stage_mask = src.src_stage_mask;
  p_dst->dst_stage_mask = src.dst_stage_mask;
  p_dst->src_access_mask = src.src_access_mask;
  p_dst->dst_access_mask = src.dst_access_mask;
  if constexpr (requires(_src_t src_t, _dst_t dst_t) 
  {
    src_t.old_layout;
    src_t.new_layout;
    dst_t.old_layout;
    dst_t.new_layout;
  }) 
  {
    p_dst->old_layout = src.old_layout;
    p_dst->new_layout = src.new_layout;
  }
}

template <typename _src_t, typename _dst_t> 
inline static void copy_vk_barrier(const _src_t &src, _dst_t *p_dst) 
{
  p_dst->srcStageMask = src.src_stage_mask;
  p_dst->dstStageMask = src.dst_stage_mask;
  p_dst->srcAccessMask = src.src_access_mask;
  p_dst->dstAccessMask = src.dst_access_mask;
  if constexpr (requires(_src_t src_t, _dst_t dst_t) 
  {
    src_t.old_layout;
    src_t.new_layout;
    dst_t.oldLayout;
    dst_t.newLayout;
  }) 
  {
    p_dst->oldLayout = src.old_layout;
    p_dst->newLayout = src.new_layout == VK_IMAGE_LAYOUT_UNDEFINED 
                                       ? src.old_layout : src.new_layout;
  }
}

} // namespace vkpp_rg::executor

#endif // VKPP_BARRIER_HPP