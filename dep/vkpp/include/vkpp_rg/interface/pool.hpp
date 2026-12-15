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

#ifndef VKPP_RG_POOL_HPP
#define VKPP_RG_POOL_HPP

#include "object.hpp"

#include <cinttypes>
#include <cstdio>
#include <memory>
#include <optional>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <variant>

namespace vkpp_rg::interface 
{

// Value Wrapper
template <typename _type> 
class value 
{
private:
  inline constexpr static bool k_uptr = !std::is_final_v<_type>;

  mutable std::conditional_t<k_uptr, std::unique_ptr<_type>, std::optional<_type>> m_value;

public:
  template <typename _type_to_cons>
  inline constexpr static bool k_can_construct =
    k_uptr ? std::is_constructible_v<_type *, _type_to_cons *> 
           : std::is_same_v<_type, _type_to_cons>;
  
  template <typename _type_to_get>
  inline constexpr static bool k_can_get =
    k_uptr ? (std::is_base_of_v<_type, _type_to_get> 
          || std::is_base_of_v<_type_to_get, _type> 
          || std::is_same_v<_type, _type_to_get>)
          : (std::is_base_of_v<_type_to_get, _type> 
          || std::is_same_v<_type, _type_to_get>);

  template <typename _type_to_cons, typename... _args, typename = std::enable_if_t<k_can_construct<_type_to_cons>>>
  inline _type_to_cons *construct(_args &&...args) 
  {
    if constexpr (k_uptr) 
    {
      auto ptr = std::make_unique<_type_to_cons>(std::forward<_args>(args)...);
      _type_to_cons *ret = ptr.get();
      m_value = std::move(ptr);
      return ret;
    } 
    else 
    {
      m_value = _type_to_cons(std::forward<_args>(args)...);
      return std::addressof(*m_value);
    }
  }

  template <typename _type_to_get = _type, typename = std::enable_if_t<k_can_get<_type_to_get>>>
  inline _type_to_get *get() const 
  {
    _type *ptr = std::addressof(*m_value);
    if constexpr (std::is_same_v<_type, _type_to_get>)
      return ptr;
    else
      return dynamic_cast<_type_to_get *>(ptr);
  }
};

// Variant Wrapper
template <typename... _types> 
class variant 
{
private:
  std::variant<value<_types>...> m_variant;

  template <std::size_t I> 
  using type_at = std::tuple_element_t<I, std::tuple<_types...>>;

  template <typename _type_to_cons, size_t I = 0> 
  inline static constexpr size_t get_construct_index() 
  {
    if constexpr (I >= sizeof...(_types)) 
    {
      return -1;
    } 
    else 
    {
      if constexpr (value<type_at<I>>::template k_can_construct<_type_to_cons>)
        return I;
      else
        return (get_construct_index<_type_to_cons, I + 1>());
    }
  }

  template <typename _type_to_get, size_t I = 0> 
  inline static constexpr bool can_get() 
  {
    if constexpr (I >= sizeof...(_types))
      return false;
    else 
    {
      if constexpr (value<type_at<I>>::template k_can_get<_type_to_get>)
        return true;
      return can_get<_type_to_get, I + 1>();
    }
  }

public:
  template <typename _type_to_cons> 
  inline constexpr static bool k_can_construct = get_construct_index<_type_to_cons>() != -1;
  
  template <typename _type_to_get> 
  inline constexpr static bool k_can_get = can_get<_type_to_get>();

  template <typename _type_to_cons, typename... _args, typename = std::enable_if_t<k_can_construct<_type_to_cons>>>
  inline _type_to_cons *construct(_args &&...args) 
  {
    constexpr auto k_index = get_construct_index<_type_to_cons>();
    m_variant.template emplace<value<type_at<k_index>>>();
    return std::visit(
      [&](auto &v) -> _type_to_cons * 
      {
        if constexpr (std::decay_t<decltype(v)>::template k_can_construct<_type_to_cons>)
          return v.template construct<_type_to_cons>(std::forward<_args>(args)...);
        else
          return nullptr;
      },
      m_variant);
  }
  
  template <typename _type_to_get, typename = std::enable_if_t<k_can_get<_type_to_get>>> 
  inline _type_to_get *get() const 
  {
    return std::visit(
      [](const auto &v) -> _type_to_get * 
      {
        if constexpr (std::decay_t<decltype(v)>::template k_can_get<_type_to_get>)
          return v.template get<_type_to_get>();
        else
          return nullptr;
      },
      m_variant);
  }

  template <typename _visitor> 
  inline std::invoke_result_t<_visitor, const type_at<0> *> visit(_visitor &&visitor) const 
  {
    return std::visit(
      [&visitor](const auto &v) 
      { 
        return visitor(v.template get<>()); 
      }, m_variant);
  }
};

// Wrapper
template <typename _type> 
struct wrapper_aux_t 
{
  using T = value<_type>;
};
template <typename... _types> 
struct wrapper_aux_t<variant<_types...>> 
{
  using T = variant<_types...>;
};

template <typename _type> 
using wrapper = typename wrapper_aux_t<_type>::T;

// Pool Data
template <typename _type> 
using pool_data = std::unordered_map<pool_key, wrapper<_type>, pool_key::hash_t>;

template <typename _derived, typename _type> 
class pool 
{
private:
  pool_data<_type> m_data;

public:
  inline pool() = default;
  inline virtual ~pool() = default;

protected:
  inline const pool_data<_type> &get_pool_data() const { return m_data; }

  template <typename _type_to_cons, typename... _args> 
  inline _type_to_cons *construct(const pool_key &key, _args &&...args) 
  {
    auto it = m_data.emplace(key, wrapper<_type>{});
    if constexpr (std::is_base_of_v<object_base, _type_to_cons>) 
    {
      static_assert(std::is_base_of_v<object_base, _derived>);
      return it.first->second.template construct<_type_to_cons>(
        parent_t{
          .p_pool_key = &it.first->first,
          .p_var_parent = (object_base *)static_cast<const _derived *>(this)
        },
        std::forward<_args>(args)...);
    } 
    else
      return it.first->second.template construct<_type_to_cons>(std::forward<_args>(args)...);
  }
  
  inline bool exist(const pool_key &key) const { return m_data.count(key); }
  
  inline void release(const pool_key &key) { m_data.erase(key); }
  
  template <typename _type_to_get> 
  inline _type_to_get *get(const pool_key &key) const 
  {
    auto it = m_data.find(key);
    return it == m_data.end() ? nullptr : it->second.template get<_type_to_get>();
  }

  inline void clear() { m_data.clear(); }
};

} // namespace vkpp_rg::interface

#endif // VKPP_RG_POOL_HPP