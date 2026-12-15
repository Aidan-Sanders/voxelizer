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

#ifndef VKPP_DEF_EXE_RESOURCE_META_HPP
#define VKPP_DEF_EXE_RESOURCE_META_HPP

#include "dependency.hpp"

namespace vkpp_rg_executor 
{

class metadata 
{
private:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
    const dependency &dep;
  };

  std::vector<const resource_base *> m_internal_root_resources, 
                                     m_internal_resources, 
                                     m_external_resources;

  static auto get_size(const args_t &args, const auto &size_variant);

  static void combine_image(const metadata::args_t &args, 
                            const internal_image auto *p_alloc_image);
  
  static void combine_buffer(const metadata::args_t &args, 
                             const internal_buffer auto *p_alloc_buffer);

  void classify_resources(const args_t &args);

  void fetch_external_infos(const args_t &args);

  void fetch_alloc_sizes(const args_t &args);

  static void fetch_alloc_usages(const args_t &args);

  void propagate_alloc_info(const args_t &args);

  static void fetch_render_areas(const args_t &args);

  static auto &get_meta(const pass_base *p_pass) 
  { 
    return get_pass_info(p_pass).metadata; 
  }

  static auto &get_meta(const resource_base *p_resource) 
  { 
    return get_resource_info(p_resource).metadata; 
  }

  static auto &get_alloc(const image_base *p_image) 
  { 
    return get_meta(p_image).image_alloc; 
  }

  static auto &get_alloc(const buffer_base *p_buffer) 
  { 
    return get_meta(p_buffer).buffer_alloc; 
  }

  static auto &get_view(const image_base *p_image) 
  { 
    return get_meta(p_image).image_view; 
  }

  static auto &get_view(const buffer_base *p_buffer) 
  { 
    return get_meta(p_buffer).buffer_view; 
  }

public:
  static metadata create(const args_t &args);

  // Internal Alloc Info (on Internal Root Resources)
  static const auto &get_alloc_info(const image_base *p_image) 
  { 
    return get_alloc(p_image); 
  }
  
  static const auto &get_alloc_info(const buffer_base *p_buffer) 
  { 
    return get_alloc(p_buffer); 
  }

  // Internal View Info (on Internal Resources)
  static const auto &get_view_info(const image_base *p_image) 
  { 
    return get_view(p_image); 
  }
  
  static const auto &get_view_info(const buffer_base *p_buffer) 
  { 
    return get_view(p_buffer); 
  }

  // Resource Arrays
  const auto &get_int_resources() const 
  { 
    return m_internal_resources; 
  }
  
  const auto &get_int_root_resources() const 
  { 
    return m_internal_root_resources; 
  }
  
  const auto &get_ext_resources() const 
  { 
    return m_external_resources; 
  }

  // Pass RenderArea
  static render_pass_area_t get_pass_render_area(
    const pass_base *p_pass) 
  { 
    return get_meta(p_pass).render_area; 
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_DEF_EXE_RESOURCE_META_HPP