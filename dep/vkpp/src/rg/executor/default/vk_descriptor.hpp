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

#ifndef VKPP_RG_DEF_EXE_VK_DESCRIPTOR_HPP
#define VKPP_RG_DEF_EXE_VK_DESCRIPTOR_HPP

#include "vk_allocation.hpp"

#include "../hash.hpp"
#include "../vk_helper.hpp"

#include <span>

namespace vkpp_rg_executor 
{

class vk_descriptor 
{
private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
    const metadata &meta;
    const vk_allocation &allocation;
  };

  vkpp::ptr<vkpp::device> m_device_ptr;

  static auto &get_desc_info(const pass_base *p_pass) 
  { 
    return get_pass_info(p_pass).vk_descriptor; 
  }

  static void collect_pass_bindings(const pass_base *p_pass);
  
  void create_vk_sets(const args_t &args);
  
  void vk_update_internal(std::span<const pass_base *const> passes);

public:
  static vk_descriptor create(const vkpp::ptr<vkpp::device> &device_ptr, 
                              const args_t &args);
  
  void vk_update_external(std::span<const pass_base *const> passes) const;
  
  static const vkpp::ptr<vkpp::descriptor_set> &get_vk_descriptor_set(
    const pass_base *p_pass) 
  {
    return get_desc_info(p_pass).vk_set;
  }
  static const vkpp::ptr<vkpp::descriptor_set_layout> &get_vk_descriptor_set_layout(const pass_base *p_pass) 
  {
    return get_desc_info(p_pass).vk_layout;
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_RG_DEF_EXE_VK_DESCRIPTOR_HPP