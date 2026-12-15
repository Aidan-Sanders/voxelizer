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

#ifndef VKPP_RG_COLLECTOR_HPP
#define VKPP_RG_COLLECTOR_HPP

#include <map>

#include "error.hpp"
#include <vkpp_rg/interface/render_graph.hpp>

#include "info.hpp"

namespace vkpp_rg_executor 
{

using namespace vkpp_rg::interface;

class collection 
{
private:
  std::map<global_key, const pass_base *> m_passes;
  std::map<global_key, const input_base *> m_inputs;
  std::map<global_key, const resource_base *> m_resources;
  mutable std::vector<pass_info_t> m_pass_infos;
  mutable std::vector<input_info_t> m_input_infos;
  mutable std::vector<resource_info_t> m_resource_infos;

  template <typename _container> void collect_resources(const _container &pool);
  template <typename _container> void collect_passes(const _container &pool);
  template <typename _container> void collect_inputs(const _container &pool);
  
  void make_infos();

public:
  static collection create(const render_graph_base &rg);

  inline const pass_base *find_pass(const global_key &key) const 
  {
    auto it = m_passes.find(key);
    if (it == m_passes.end())
      throw_error(error::pass_not_found_t{.key = key});
    return it->second;
  }
  
  inline const input_base *find_input(const global_key &key) const 
  {
    auto it = m_inputs.find(key);
    if (it == m_inputs.end())
      throw_error(error::input_not_found_t{.key = key});
    return it->second;
  }
  
  inline const resource_base *find_resource(const global_key &key) const 
  {
    auto it = m_resources.find(key);
    if (it == m_resources.end())
      throw_error(error::resource_not_found_t{.key = key});
    return it->second;
  }

  void clear_info() const {}

  template <typename _info_t, typename _member_t, typename... _args>
  void clear_info(_member_t _info_t::*p_member, _args &&...args) const 
  {
    static_assert(std::convertible_to<_info_t, pass_info_t> 
               || std::convertible_to<_info_t, resource_info_t> 
               || std::convertible_to<_info_t, input_info_t>);

    if constexpr (std::convertible_to<_info_t, pass_info_t>) 
    {
      for (pass_info_t &pass_info : m_pass_infos)
        pass_info.*p_member = {};
    } 
    else if constexpr (std::convertible_to<_info_t, resource_info_t>) 
    {
      for (resource_info_t &info : m_resource_infos)
        info.*p_member = {};
    } 
    else if constexpr (std::convertible_to<_info_t, input_info_t>) 
    {
      for (input_info_t &info : m_input_infos)
        info.*p_member = {};
    }

    clear_info(std::forward<_args>(args)...);
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_RG_COLLECTOR_HPP