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

#ifndef VKPP_RG_PASS_HPP
#define VKPP_RG_PASS_HPP

#include <concepts>

#include "input_pool.hpp"
#include "resource_pool.hpp"

#include <vkpp/command_buffer.hpp>
#include <vkpp/compute_pipeline.hpp>
#include <vkpp/graphics_pipeline.hpp>

namespace vkpp_rg::interface 
{

enum class pass_type : uint8_t { k_graphics, k_compute, k_transfer, k_group };

struct render_pass_area_t 
{
  VkExtent2D extent{};
  uint32_t layers{};
  inline bool operator==(const render_pass_area_t &r) const 
  {
    return std::tie(extent.width, extent.height, layers) == std::tie(
      r.extent.width, r.extent.height, r.layers);
  }
};

using render_pass_area_func = std::function<render_pass_area_t(const VkExtent2D &)>;

class graphics_pass_base;
class pass_base : public object_base 
{
private:
  pass_type m_type{};

public:
  inline pass_base(parent_t parent, pass_type type) 
  : object_base(parent), m_type{type} {};
  
  inline ~pass_base() override = default;

  inline pass_type get_type() const { return m_type; }

  template <typename Visitor> 
  inline std::invoke_result_t<Visitor, graphics_pass_base *> visit(Visitor &&visitor) const;

  virtual void cmd_execute(const vkpp::ptr<vkpp::command_buffer> &command_buffer) const = 0;
};

template <typename Derived> 
class pass_pool : public pool<Derived, pass_base> 
{
private:
  using pool_base = pool<Derived, pass_base>;

public:
  inline pass_pool() = default;
  
  inline ~pass_pool() override = default;

  inline const auto &get_pass_pool_data() const { return pool_base::get_pool_data(); }

protected:
  template <typename PassType, typename... Args>
  inline PassType *create_pass(const pool_key &pass_key, Args &&...args) 
  {
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_pass_changed);
    return pool_base::template construct<PassType, Args...>(pass_key, std::forward<Args>(args)...);
  }
  
  template <typename PassType = pass_base> 
  inline PassType *get_pass(const pool_key &pass_key) const 
  {
    return pool_base::template get<PassType>(pass_key);
  }
  
  inline void clear_passes() 
  {
    pool_base::clear();
    static_cast<object_base *>(static_cast<Derived *>(this))->emit_event(event::k_pass_changed);
  }
};

class graphics_pass_base : public pass_base,
                           public input_pool<graphics_pass_base>,
                           public resource_pool<graphics_pass_base>,
                           public attachment_input_slot<graphics_pass_base>,
                           public descriptor_input_slot<graphics_pass_base> 
{
private:
  std::optional<render_pass_area_t> m_opt_area = std::nullopt;
  std::optional<render_pass_area_func> m_opt_area_func = std::nullopt;

public:
  inline constexpr pass_type get_type() const { return pass_type::k_graphics; }

  inline graphics_pass_base(parent_t parent) : pass_base(parent, pass_type::k_graphics) {}
  inline ~graphics_pass_base() override = default;

  uint32_t get_subpass() const;
  
  const vkpp::ptr<vkpp::render_pass> &get_vk_render_pass() const;

  const vkpp::ptr<vkpp::descriptor_set_layout> &get_vk_descriptor_set_layout() const;
  
  const vkpp::ptr<vkpp::descriptor_set> &get_vk_descriptor_set() const;

  const image_base *get_input_image(const pool_key &input_key) const;
  
  const buffer_base *get_input_buffer(const pool_key &input_key) const;

  inline void set_render_area(VkExtent2D extent, uint32_t layer = 1) 
  {
    if (m_opt_area_func || !m_opt_area || m_opt_area != render_pass_area_t{extent, layer})
      emit_event(event::k_render_area_changed);
    
    m_opt_area = render_pass_area_t{extent, layer};
    m_opt_area_func = std::nullopt;
  }

  inline void set_render_area(const render_pass_area_func &area_func) 
  {
    if (m_opt_area || !m_opt_area_func)
      emit_event(event::k_render_area_changed);
    
    m_opt_area = std::nullopt;
    m_opt_area_func = area_func;
  }
  
  inline void clear_render_area() 
  {
    if (m_opt_area || m_opt_area_func)
      emit_event(event::k_render_area_changed);
    
    m_opt_area = std::nullopt;
    m_opt_area_func = std::nullopt;
  }
  
  inline std::optional<std::variant<render_pass_area_t, render_pass_area_func>> get_opt_render_area() const 
  {
    if (m_opt_area)
      return *m_opt_area;
    
    if (m_opt_area_func)
      return *m_opt_area_func;
    
    return std::nullopt;
  }

  inline void update_pipeline() { emit_event(event::k_update_pipeline); }
  
  virtual vkpp::ptr<vkpp::graphics_pipeline> create_pipeline() const = 0;
  
  const vkpp::ptr<vkpp::pipeline_base> &get_vk_pipeline() const;
};

class compute_pass_base : public pass_base,
                          public input_pool<compute_pass_base>,
                          public resource_pool<compute_pass_base>,
                          public descriptor_input_slot<compute_pass_base> 
{
public:
  inline constexpr pass_type get_type() const { return pass_type::k_compute; }

  inline compute_pass_base(parent_t parent) : pass_base(parent, pass_type::k_compute) {}
  inline ~compute_pass_base() override = default;

  virtual vkpp::ptr<vkpp::compute_pipeline> create_pipeline() const = 0;
  
  inline void update_pipeline() { emit_event(event::k_update_pipeline); }
  
  const vkpp::ptr<vkpp::pipeline_base> &get_vk_pipeline() const;

  const image_base *get_input_image(const pool_key &input_key) const;

  const buffer_base *get_input_buffer(const pool_key &input_key) const;

  const vkpp::ptr<vkpp::descriptor_set_layout> &get_vk_descriptor_set_layout() const;

  const vkpp::ptr<vkpp::descriptor_set> &get_vk_descriptor_set() const;
};

class transfer_pass_base : public pass_base, 
                           public input_pool<transfer_pass_base>, 
                           public resource_pool<transfer_pass_base> 
{
public:
  inline constexpr pass_type get_type() const { return pass_type::k_transfer; }

  const image_base *get_input_image(const pool_key &input_key) const;
  
  const buffer_base *get_input_buffer(const pool_key &input_key) const;

  inline transfer_pass_base(parent_t parent) : pass_base(parent, pass_type::k_transfer) {}
  
  inline ~transfer_pass_base() override = default;
};

class pass_group_base : public pass_base, 
                        public resource_pool<pass_group_base>, 
                        public pass_pool<pass_group_base> 
{
public:
  inline constexpr pass_type get_type() const { return pass_type::k_group; }

  void cmd_execute(const vkpp::ptr<vkpp::command_buffer> &) const final {}

  inline pass_group_base(parent_t parent) : pass_base(parent, pass_type::k_group) {}
  
  inline ~pass_group_base() override = default;
};

template <typename Visitor> 
std::invoke_result_t<Visitor, graphics_pass_base *> pass_base::visit(Visitor &&visitor) const 
{
  switch (get_type()) 
  {
  case pass_type::k_graphics:
    return visitor(static_cast<const graphics_pass_base *>(this));
  case pass_type::k_compute:
    return visitor(static_cast<const compute_pass_base *>(this));
  case pass_type::k_transfer:
    return visitor(static_cast<const transfer_pass_base *>(this));
  case pass_type::k_group:
    return visitor(static_cast<const pass_group_base *>(this));
  default:
    assert(false);
  }
  return visitor(static_cast<const graphics_pass_base *>(nullptr));
}

template <typename T>
concept pass_with_input = !std::derived_from<T, pass_group_base>;

template <typename T>
concept pass_with_pipeline = std::derived_from<T, compute_pass_base> 
                          || std::derived_from<T, graphics_pass_base>;

} // namespace vkpp_rg::interface

#endif // VKPP_RG_PASS_HPP