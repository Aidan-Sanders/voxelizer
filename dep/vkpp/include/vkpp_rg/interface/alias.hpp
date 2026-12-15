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

#ifndef VKPP_RG_ALIAS_HPP
#define VKPP_RG_ALIAS_HPP

#include <cassert>

#include "key.hpp"
#include "resource_type.hpp"

namespace vkpp_rg::interface {

enum class alias_state : uint8_t { k_raw, k_output };

#define MAKE_ALIAS_CLASS_VAL(Type, State) uint8_t(static_cast<uint8_t>(State) << 1u | static_cast<uint8_t>(Type))

enum class alias_class : uint8_t 
{
  k_raw_image = MAKE_ALIAS_CLASS_VAL(resource_type::k_image, alias_state::k_raw),
  k_raw_buffer = MAKE_ALIAS_CLASS_VAL(resource_type::k_buffer, alias_state::k_raw),
  k_output_image = MAKE_ALIAS_CLASS_VAL(resource_type::k_image, alias_state::k_output),
  k_output_buffer = MAKE_ALIAS_CLASS_VAL(resource_type::k_buffer, alias_state::k_output),
};

inline constexpr alias_class make_alias_class(resource_type type, alias_state state) 
{
  return static_cast<alias_class>(MAKE_ALIAS_CLASS_VAL(type, state));
}

inline constexpr resource_type get_resource_type(alias_class res_class) 
{
  return static_cast<resource_type>(uint8_t(static_cast<uint8_t>(res_class) & 1u));
}

inline constexpr alias_state get_alias_state(alias_class res_class) 
{
  return static_cast<alias_state>(uint8_t(static_cast<uint8_t>(res_class) >> 1u));
}

#undef MAKE_ALIAS_CLASS_VAL

class raw_image_alias;
class raw_buffer_alias;

class alias_base 
{
private:
  alias_class m_class{};
  global_key m_source;

public:
  inline virtual ~alias_base() = default;
  
  inline alias_base() = default;
  
  inline alias_base(alias_class alias_class, global_key key) 
  : m_class{alias_class}, m_source{std::move(key)} {}

  inline resource_type get_type() const { return get_resource_type(m_class); }
  
  inline alias_state get_state() const { return get_alias_state(m_class); }
  
  inline alias_class get_class() const { return m_class; }
  
  inline bool empty() const { return m_source.empty(); }
  
  inline explicit operator bool() const { return !empty(); }

  inline const global_key &get_source_key() const { return m_source; }

  template <typename Visitor>
  inline std::invoke_result_t<Visitor, const raw_image_alias *> visit(Visitor &&visitor) const;
};

class image_base;
class image_input;
class image_alias_base : public alias_base 
{
public:
  inline ~image_alias_base() override = default;

  inline image_alias_base() = default;

  inline image_alias_base(alias_state state, global_key source)
  : alias_base(make_alias_class(resource_type::k_image, state), 
    std::move(source)) {}

  inline resource_type get_type() const { return resource_type::k_image; }

  template <typename Visitor>
  inline std::invoke_result_t<Visitor, const raw_image_alias *> visit(Visitor &&visitor) const;
};

class raw_image_alias final : public image_alias_base 
{
public:
  inline ~raw_image_alias() final = default;
  
  inline raw_image_alias() = default;
  
  raw_image_alias(const image_base *image);

  inline resource_type get_type() const { return resource_type::k_image; }
  
  inline alias_state get_state() const { return alias_state::k_raw; }
  
  inline alias_class get_class() const { return alias_class::k_raw_image; }
};

class output_image_alias final : public image_alias_base 
{
public:
  inline ~output_image_alias() final = default;
  
  inline output_image_alias() = default;
  
  output_image_alias(const image_input *input);

  inline global_key get_source_pass_key() const { return get_source_key().get_prefix(); }

  inline resource_type get_type() const { return resource_type::k_image; }
  
  inline alias_state get_state() const { return alias_state::k_output; }
  
  inline alias_class get_class() const { return alias_class::k_output_image; }
};

class buffer_base;
class buffer_input;
class buffer_alias_base : public alias_base 
{
public:
  inline ~buffer_alias_base() override = default;
  
  inline buffer_alias_base() = default;
  
  inline buffer_alias_base(alias_state state, global_key source)
  : alias_base(make_alias_class(resource_type::k_buffer, state), 
    std::move(source)) {}

  inline resource_type get_type() const { return resource_type::k_buffer; }

  template <typename Visitor>
  inline std::invoke_result_t<Visitor, const raw_buffer_alias *> visit(Visitor &&visitor) const;
};

class raw_buffer_alias final : public buffer_alias_base 
{
public:
  inline ~raw_buffer_alias() final = default;
  
  inline raw_buffer_alias() = default;
  
  raw_buffer_alias(const buffer_base *buffer);

  inline resource_type get_type() const { return resource_type::k_buffer; }
  
  inline alias_state get_state() const { return alias_state::k_raw; }
  
  inline alias_class get_class() const { return alias_class::k_raw_buffer; }
};

class output_buffer_alias final : public buffer_alias_base 
{
public:
  inline ~output_buffer_alias() final = default;
  
  inline output_buffer_alias() = default;
  
  output_buffer_alias(const buffer_input *input);

  inline global_key get_source_pass_key() const { return get_source_key().get_prefix(); }

  inline resource_type get_type() const { return resource_type::k_buffer; }
  
  inline alias_state get_state() const { return alias_state::k_output; }
  
  inline alias_class get_class() const { return alias_class::k_output_buffer; }
};

template <typename Visitor>
std::invoke_result_t<Visitor, const raw_image_alias *> alias_base::visit(Visitor &&visitor) const 
{
  switch (get_class()) 
  {
  case alias_class::k_raw_image:
    return visitor(static_cast<const raw_image_alias *>(this));
  case alias_class::k_raw_buffer:
    return visitor(static_cast<const raw_buffer_alias *>(this));
  case alias_class::k_output_image:
    return visitor(static_cast<const output_image_alias *>(this));
  case alias_class::k_output_buffer:
    return visitor(static_cast<const output_buffer_alias *>(this));
  }
  assert(false);
  return visitor(static_cast<const raw_image_alias *>(nullptr));
}

template <typename Visitor>
std::invoke_result_t<Visitor, const raw_image_alias *> image_alias_base::visit(Visitor &&visitor) const 
{
  switch (get_state()) 
  {
  case alias_state::k_raw:
    return visitor(static_cast<const raw_image_alias *>(this));
  case alias_state::k_output:
    return visitor(static_cast<const output_image_alias *>(this));
  }
  assert(false);
  return visitor(static_cast<const raw_image_alias *>(nullptr));
}

template <typename Visitor>
std::invoke_result_t<Visitor, const raw_buffer_alias *> buffer_alias_base::visit(Visitor &&visitor) const 
{
  switch (get_state()) 
  {
  case alias_state::k_raw:
    return visitor(static_cast<const raw_buffer_alias *>(this));
  case alias_state::k_output:
    return visitor(static_cast<const output_buffer_alias *>(this));
  }
  assert(false);
  return visitor(static_cast<const raw_buffer_alias *>(nullptr));
}

template <typename T>
concept raw_alias = std::same_as<T, raw_buffer_alias> || std::same_as<T, raw_image_alias>;

template <typename T>
concept output_alias = std::same_as<T, output_buffer_alias> || std::same_as<T, output_image_alias>;

} // namespace vkpp_rg::interface

#endif // VKPP_ALIAS_HPP