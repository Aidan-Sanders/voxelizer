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

#ifndef VKPP_RG_BASE_HPP
#define VKPP_RG_BASE_HPP

#include "event.hpp"
#include "key.hpp"

#include <variant>

namespace vkpp_rg::interface {

template <class... Ts>
struct overloaded_t : Ts... {
    using Ts::operator()...;

    // Add a constructor to accept two lambdas
    overloaded_t(Ts... args) : Ts(args)... {}
};

// Template deduction guide remains unchanged
template <class... Ts>
overloaded_t(Ts...) -> overloaded_t<Ts...>;


class render_graph_base;
class object_base;

struct parent_t 
{
  const pool_key *p_pool_key;
  std::variant<render_graph_base *, const object_base *> p_var_parent;
};

class object_base 
{
private:
  render_graph_base *m_p_render_graph{};
  const object_base *m_p_parent_object{};
  const pool_key *m_p_key{};
  mutable void *m_p_executor_info{};

public:
  inline explicit object_base(parent_t parent) 
  : m_p_key{parent.p_pool_key} 
  {
    std::visit(overloaded_t(
        [this](render_graph_base *p_rg) { m_p_render_graph = p_rg; },
        [this](const object_base *p_obj) {
          m_p_render_graph = p_obj->get_render_graph_ptr();
          m_p_parent_object = p_obj;
        }
      ),
      parent.p_var_parent
    );
  }

  inline virtual ~object_base() = default;

  inline render_graph_base *get_render_graph_ptr() const { return m_p_render_graph; }
  
  inline const pool_key &get_key() const { return *m_p_key; }
  
  inline global_key get_global_key() const 
  {
    return m_p_parent_object ? global_key{
      m_p_parent_object->get_global_key(), *m_p_key
    } : global_key{*m_p_key};
  }
  
  void emit_event(event e) ;

  inline void __set_p_executor_info(void *p_info) const { m_p_executor_info = p_info; }
  
  template <typename T> inline T *__get_p_executor_info() const { return (T *)m_p_executor_info; }
};

} // namespace vkpp_rg::interface

#endif // VKPP_RG_BASE_HPP