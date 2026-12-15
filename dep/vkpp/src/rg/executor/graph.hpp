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

#ifndef VKPP_GRAPH_HPP
#define VKPP_GRAPH_HPP

#include <cinttypes>
#include <optional>
#include <ranges>
#include <unordered_map>
#include <vector>

#include "graph_algo.hpp"

namespace vkpp_rg::executor 
{

template <typename _vertex_id_t, typename _edge_t, 
          typename _vertex_filter, typename _edge_filter> 
class graph_view;

template <typename _vertex_id_t, typename _edge_t>
class graph : public graph_algo<graph<_vertex_id_t, _edge_t>, 
                                _vertex_id_t, _edge_t> 
{
private:
  struct vertex_info_t 
  {
    std::vector<std::size_t> in, out;
  };

  struct edge_info_t 
  {
    _edge_t e;
    _vertex_id_t from, to;
  };

  std::unordered_map<_vertex_id_t, vertex_info_t> m_vertices;
  std::vector<edge_info_t> m_edges;

public:
  struct in_edge_iterator_t 
  {
    _vertex_id_t from;
    const _edge_t &e;
    std::size_t edge_id;
  };

  struct out_edge_iterator_t 
  {
    _vertex_id_t to;
    const _edge_t &e;
    std::size_t edge_id;
  };

  struct edge_iterator_t 
  {
    _vertex_id_t from, to;
    const _edge_t &e;
    std::size_t edge_id;
  };

  void add_vertex(_vertex_id_t vertex) 
  { 
    m_vertices.insert({vertex, vertex_info_t{}}); 
  }

  std::size_t add_edge(_vertex_id_t from, _vertex_id_t to, 
                       _edge_t edge) 
  {
    std::size_t edge_id = m_edges.size();
    m_edges.emplace_back(edge_info_t{
      .e = std::move(edge),
      .from = from,
      .to = to,
    });

    m_vertices[from].out.push_back(edge_id);
    m_vertices[to].in.push_back(edge_id);
    return edge_id;
  }

  bool has_vertex(_vertex_id_t vertex) const 
  { 
    return m_vertices.count(vertex); 
  }

  auto get_out_edges(_vertex_id_t vertex) const 
  {
    return m_vertices.at(vertex).out | std::views::transform(
      [this](std::size_t edge_id) -> out_edge_iterator_t 
      {
        return out_edge_iterator_t{
          m_edges[edge_id].to,
          m_edges[edge_id].e, 
          edge_id
        };
      }
    );
  }

  auto get_in_edges(_vertex_id_t vertex) const 
  {
    return m_vertices.at(vertex).in | std::views::transform(
      [this](std::size_t edge_id) -> in_edge_iterator_t 
      {
        return in_edge_iterator_t{
          m_edges[edge_id].from, 
          m_edges[edge_id].e,
          edge_id};
        }
      );
  }

  auto get_edges() const 
  {
    return m_edges | std::views::transform(
      [this](const edge_info_t &edge_info) -> edge_iterator_t 
      {
        std::size_t edge_id = &edge_info - m_edges.data();
        return edge_iterator_t{
          edge_info.from, 
          edge_info.to, 
          edge_info.e, 
          edge_id};
      }
    );
  }

  _vertex_id_t get_from_vertex(std::size_t edge_id) const 
  { 
    return m_edges[edge_id].from; 
  }

  _vertex_id_t get_to_vertex(std::size_t edge_id) const 
  { 
    return m_edges[edge_id].to; 
  }
  
  const _edge_t &get_edge(std::size_t edge_id) const 
  { 
    return m_edges[edge_id].e; 
  }
  
  _edge_t &get_edge(std::size_t edge_id) 
  { 
    return m_edges[edge_id].e; 
  }

  auto get_vertices() const 
  {
    return m_vertices | std::views::transform(
      [](const std::pair<_vertex_id_t, vertex_info_t> &pair) -> _vertex_id_t 
      { 
        return pair.first; 
      }
    );
  }

  template <typename _vertex_filter, typename _edge_filter>
  graph_view<_vertex_id_t, _edge_t, _vertex_filter, _edge_filter> 
  make_view(_vertex_filter &&vertex_filter, _edge_filter &&edge_filter) const 
  {
    return graph_view<_vertex_id_t, _edge_t, _vertex_filter, _edge_filter>(
      *this, std::forward<_vertex_filter>(vertex_filter), 
             std::forward<_edge_filter>(edge_filter));
  }
};

template <typename _vertex_id_t, typename _edge_t, 
          typename _vertex_filter, typename _edge_filter>
class graph_view : public graph_algo<
                            graph_view<
                              _vertex_id_t, _edge_t, 
                              _vertex_filter, _edge_filter>, 
                            _vertex_id_t, _edge_t> 
{
private:
  const graph<_vertex_id_t, _edge_t> &m_graph_ref;
  _vertex_filter m_vertex_filter;
  _edge_filter m_edge_filter;

  using edge_iterator     = typename graph<_vertex_id_t, _edge_t>::edge_iterator_t;
  using in_edge_iterator  = typename graph<_vertex_id_t, _edge_t>::in_edge_iterator_t;
  using out_edge_iterator = typename graph<_vertex_id_t, _edge_t>::out_edge_iterator_t;

public:
  graph_view(const graph<_vertex_id_t, _edge_t> &graph_ref, 
             _vertex_filter &&vertex_filter, _edge_filter &&edge_filter)
  : m_graph_ref{graph_ref}, 
    m_vertex_filter{std::forward<_vertex_filter>(vertex_filter)},
    m_edge_filter{std::forward<_edge_filter>(edge_filter)} {}

  auto get_vertices() const 
  {
    return m_graph_ref.get_vertices() 
      | std::views::filter(
      [this](_vertex_id_t vertex) 
        { 
          return m_vertex_filter(vertex); 
        }
      );
  }
  
  auto get_edges() const 
  {
    return m_graph_ref.get_edges() 
      | std::views::filter(
        [this](const edge_iterator &it) 
        {
          return m_vertex_filter(it.from) 
              && m_vertex_filter(it.to) 
              && m_edge_filter(it.e);
        }
      );
  }

  auto get_out_edges(_vertex_id_t vertex) const 
  {
    return m_graph_ref.get_out_edges(vertex) 
      | std::views::filter(
        [this, vertex](const out_edge_iterator &it) 
        {
          return m_vertex_filter(vertex) 
              && m_vertex_filter(it.to) 
              && m_edge_filter(it.e);
        }
      );
  }

  auto get_in_edges(_vertex_id_t vertex) const 
  {
    return m_graph_ref.get_in_edges(vertex) 
      | std::views::filter(
        [this, vertex](const in_edge_iterator &it) 
        {
          return m_vertex_filter(vertex) 
              && m_vertex_filter(it.from) 
              && m_edge_filter(it.e);
        }
      );
  }
};

} // namespace vkpp_rg::executor

#endif // VKPP_GRAPH_HPP