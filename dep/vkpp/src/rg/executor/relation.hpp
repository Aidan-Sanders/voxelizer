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

#ifndef VKPP_RG_EXE_RELATION_HPP
#define VKPP_RG_EXE_RELATION_HPP

#include <cinttypes>
#include <vector>

namespace vkpp_rg::executor 
{

class relation 
{
private:
  std::size_t m_count_l{}, m_count_r{}, m_size_r{};
  std::vector<uint64_t> m_bit_matrix;

  inline static constexpr std::size_t bitset_size(std::size_t bit_count) 
  {
    return (bit_count >> 6u) + ((bit_count & 0x3f) ? 1u : 0u);
  }

  inline static constexpr bool bitset_get(const uint64_t *data, 
                                          std::size_t bit_pos) 
  {
    return data[bit_pos >> 6u] & (1ull << (bit_pos & 0x3fu));
  }

  inline static constexpr void bitset_add(uint64_t *data, 
                                          std::size_t bit_pos) 
  {
    data[bit_pos >> 6u] |= (1ull << (bit_pos & 0x3fu));
  }
  
public:
  inline relation() = default;
  inline relation(std::size_t count_l, std::size_t count_r) 
  { 
    reset(count_l, count_r); 
  }

  inline void reset(std::size_t count_l, std::size_t count_r) 
  {
    m_count_l = count_l, m_count_r = count_r;
    m_size_r = bitset_size(count_r);
    m_bit_matrix.clear();
    m_bit_matrix.resize(count_l * m_size_r);
  }

  inline void add(std::size_t l, std::size_t r) 
  { 
    bitset_add(get_row_data(l), r); 
  }
  
  inline void apply(std::size_t l_src, std::size_t l_dst) 
  {
    for (std::size_t i = 0; i < m_size_r; ++i)
      get_row_data(l_dst)[i] |= get_row_data(l_src)[i];
  }

  inline bool all(std::size_t l, const uint64_t *r_row_data) const 
  {
    // assert(m_size_r == r_set.m_size)
    for (std::size_t i = 0; i < m_size_r; ++i)
    {
      if ((get_row_data(l)[i] & r_row_data[i]) != r_row_data[i])
        return false;
    }
    return true;
  }

  inline bool get(std::size_t l, std::size_t r) const 
  { 
    return bitset_get(get_row_data(l), r); 
  }

  inline uint64_t *get_row_data(std::size_t l) 
  { 
    return m_bit_matrix.data() + l * m_size_r; 
  }
  
  inline const uint64_t *get_row_data(std::size_t l) const 
  { 
    return m_bit_matrix.data() + l * m_size_r; 
  }
  
  inline std::size_t get_row_size() const { return m_size_r; }

  inline relation get_inversed() const 
  {
    relation trans{m_count_r, m_count_l};
    for (std::size_t r = 0; r < m_count_r; ++r)
      for (std::size_t l = 0; l < m_count_l; ++l)
        if (get(l, r))
          trans.add(r, l);
    return trans;
  }
};

} // namespace vkpp_rg::executor

#endif // VKPP_RG_EXE_RELATION_HPP