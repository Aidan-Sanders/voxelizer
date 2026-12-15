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

#ifndef VKPP_RG_KEY_HPP
#define VKPP_RG_KEY_HPP

#include <cinttypes>
#include <concepts>
#include <limits>
#include <numeric>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace vkpp_rg::interface 
{

class pool_key 
{
public:
  using length_type = uint8_t;
  using id_type = uint32_t;
  
  inline constexpr static const std::size_t k_max_str_len = 32 - sizeof(length_type) - sizeof(id_type);

private:
  union {
    struct {
      id_type m_id;
      length_type m_len;
      char m_str[k_max_str_len];
    };
    std::tuple<uint64_t, uint64_t, uint64_t, uint64_t> _32_;
  };
  static_assert(sizeof(_32_) == 32);

public:
  inline pool_key() : _32_{} {}

  template <std::integral int_type = id_type>
  inline pool_key(std::string_view str, int_type id) 
  : m_str{}, m_len(std::min(str.length(), k_max_str_len)), m_id(id) 
  {
    std::copy(str.begin(), str.begin() + m_len, m_str);
  }

  inline pool_key(std::string_view str)
  : m_str{}, m_len(std::min(str.length(), k_max_str_len)), m_id{std::numeric_limits<id_type>::max()} 
  {
    std::copy(str.begin(), str.begin() + m_len, m_str);
  }

  inline pool_key(const pool_key &r) : _32_{r._32_} {}

  inline pool_key &operator=(const pool_key &r) 
  {
    _32_ = r._32_;
    return *this;
  }

  inline std::string_view get_name() const { return std::string_view{m_str, m_len}; }
  
  inline id_type get_id() const { return m_id; }
  
  inline void set_name(std::string_view str) 
  {
    m_len = std::min(str.length(), k_max_str_len);
    std::copy(str.begin(), str.begin() + m_len, m_str);
    std::fill(m_str + m_len, m_str + k_max_str_len, '\0');
  }

  inline void set_id(id_type id) { m_id = id; }

  inline std::string format() const 
  {
    return std::string{get_name()} + (
      m_id == std::numeric_limits<id_type>::max() ? "" : ":" + std::to_string(m_id)
    );
  }

  inline bool operator<(const pool_key &r) const { return _32_ < r._32_; }
  inline bool operator>(const pool_key &r) const { return _32_ > r._32_; }
  inline bool operator==(const pool_key &r) const { return _32_ == r._32_; }
  inline bool operator!=(const pool_key &r) const { return _32_ != r._32_; }
  
  struct hash_t 
  {
    inline std::size_t operator()(pool_key const &r) const noexcept 
    {
      return std::get<0>(r._32_) ^ std::get<1>(r._32_) ^ std::get<2>(r._32_) ^ std::get<3>(r._32_);
    }
  };
};

static_assert(sizeof(pool_key) == 32 && std::is_move_constructible_v<pool_key>);

class global_key 
{
private:
  std::vector<pool_key> m_keys;

public:
  inline global_key() = default;

  inline global_key(std::vector<pool_key> &&keys) : m_keys{std::move(keys)} {}

  inline global_key(const pool_key &pool_key) { m_keys.push_back(pool_key); }

  inline global_key(const global_key &global_key, const pool_key &pool_key) 
  : m_keys(global_key.m_keys) 
  {
    m_keys.push_back(pool_key);
  }
  
  inline global_key(global_key &&global_key, const pool_key &pool_key) 
  : m_keys(std::move(global_key.m_keys)) 
  {
    m_keys.push_back(pool_key);
  }

  inline global_key get_prefix() const 
  {
    return m_keys.empty() ? global_key{} : global_key{{m_keys.begin(), m_keys.end() - 1}};
  }

  inline bool empty() const { return m_keys.empty(); }
  
  inline bool operator<(const global_key &r) const { return m_keys < r.m_keys; }
  inline bool operator>(const global_key &r) const { return m_keys > r.m_keys; }
  inline bool operator==(const global_key &r) const { return m_keys == r.m_keys; }
  inline bool operator!=(const global_key &r) const { return m_keys != r.m_keys; }
  
  inline std::string format() const 
  {
    auto str = std::accumulate(
      m_keys.begin(), m_keys.end(), std::string{}, 
      [](std::string &&f, const pool_key &key) 
      {
        f += key.format() + '.';
          return std::move(f);
      }
    );

    if (!str.empty())
      str.pop_back();
    
    return str;
  }
};

static_assert(std::is_move_constructible_v<global_key>);

} // namespace vkpp_rg::interface

#endif // VKPP_RG_KEY_HPP