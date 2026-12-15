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

#ifndef VKPP_RG_DETAILS_RENDER_GRAPH_HPP
#define VKPP_RG_DETAILS_RENDER_GRAPH_HPP

#include "../executor/executor.hpp"
#include "object.hpp"
#include "pass.hpp"
#include "resource.hpp"
#include "result_pool.hpp"

#include <memory>

#include <vkpp/queue.hpp>

namespace vkpp_rg::interface 
{

class render_graph_base : public object_base,
                          public pass_pool<render_graph_base>,
                          public resource_pool<render_graph_base>,
                          public result_pool<render_graph_base>,
                          public vkpp::device_object_base 
{
private:
  inline static const pool_key k_rg_key = {"[RG]"};
  inline static const interface::pool_key k_exe_key = {"[EXE]"};

  VkExtent2D m_canvas_size{};
  vkpp::uptr<executor::executor> m_executor{};
  vkpp::ptr<vkpp::device> m_device_ptr;

  friend class object_base;

public:
  inline explicit render_graph_base(vkpp::ptr<vkpp::device> device_ptr)
  : object_base({
      .p_pool_key = &k_rg_key, 
      .p_var_parent = this
    }), 
    m_device_ptr{std::move(device_ptr)},
    m_executor(vkpp::make_uptr<executor::executor>(parent_t{
      .p_pool_key = &k_exe_key, 
      .p_var_parent = this
    })) {}

  inline ~render_graph_base() override = default;

  render_graph_base(const render_graph_base &) = delete;
  render_graph_base &operator=(const render_graph_base &) = delete;
  render_graph_base(render_graph_base &&) = delete;
  render_graph_base &operator=(render_graph_base &&) = delete;

  inline void set_canvas_size(const VkExtent2D &canvas_size) 
  {
    if (canvas_size.width != m_canvas_size.width 
     || canvas_size.height != m_canvas_size.height) 
    {
      m_canvas_size = canvas_size;
      emit_event(event::k_canvas_resized);
    }
  }

  inline const VkExtent2D &get_canvas_size() const { return m_canvas_size; }

  template <std::floating_point Float = float> 
  inline Float get_canvas_aspect_ratio() const 
  {
    return Float(m_canvas_size.width) / Float(m_canvas_size.height);
  }
  
  inline const executor::executor *get_executor() const 
  { 
    return m_executor.get(); 
  }

  virtual void pre_execute() const {}

  void cmd_execute(const vkpp::ptr<vkpp::command_buffer> &command_buffer) 
  {
    m_executor->cmd_execute(this, command_buffer);
  }

  inline const vkpp::ptr<vkpp::device> &get_device_ptr() const final 
  { 
    return m_device_ptr; 
  }
};

} // namespace vkpp_rg::interface

#endif // VKPP_RG_DETAILS_RENDER_GRAPH_HPP