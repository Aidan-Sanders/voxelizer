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

#include "collection.hpp"

namespace vkpp_rg_executor 
{

collection collection::create(const render_graph_base &rg) 
{
  collection c;
  c.collect_resources(rg);
  c.collect_passes(rg);
  c.make_infos();
  return c;
}

void collection::make_infos() 
{
  m_resource_infos.reserve(m_resources.size());
  for (const auto &[_, p_resource] : m_resources) 
  {
    m_resource_infos.emplace_back();
    p_resource->__set_p_executor_info(&m_resource_infos.back());
  }

  m_input_infos.reserve(m_inputs.size());
  for (const auto &[_, p_input] : m_inputs) 
  {
    m_input_infos.emplace_back();
    p_input->__set_p_executor_info(&m_input_infos.back());
  }

  m_pass_infos.reserve(m_passes.size());
  for (const auto &[_, p_pass] : m_passes) 
  {
    m_pass_infos.emplace_back();
    p_pass->__set_p_executor_info(&m_pass_infos.back());
  }
}

template <typename _container> 
void collection::collect_resources(const _container &pool) 
{
  for (const auto &[_, pool_data] : pool.get_resource_pool_data()) 
  {
    const auto *p_resource = pool_data.template get<resource_base>();
    if (p_resource == nullptr)
      throw_error(error::null_resource_t{.parent = pool.get_global_key()});
    m_resources[p_resource->get_global_key()] = p_resource;
  }
}

template <typename _container> 
void collection::collect_inputs(const _container &pool) 
{
  for (const auto &[_, pool_data] : pool.get_input_pool_data()) 
  {
    const auto *p_input = pool_data.template get<input_base>();
    if (p_input == nullptr)
      throw_error(error::null_input_t{.parent = pool.get_global_key()});
    m_inputs[p_input->get_global_key()] = p_input;
  }
}

template <typename _container> 
void collection::collect_passes(const _container &pool) 
{
  for (const auto &[_, pool_data] : pool.get_pass_pool_data()) 
  {
    const pass_base *p_pass = pool_data.template get<pass_base>();
    if (p_pass == nullptr)
      throw_error(error::null_pass_t{.parent = pool.get_global_key()});

    p_pass->visit(overloaded_t(
      [this](const pass_group_base *p_pass) 
      {
        collect_resources(*p_pass);
        collect_passes(*p_pass);
      },
      [this](const auto *p_pass) 
      {
        collect_resources(*p_pass);
        collect_inputs(*p_pass);
        m_passes[p_pass->get_global_key()] = p_pass;
      }
    ));
  }
}

} // namespace vkpp_rg_executor