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

#ifndef VKPP_GRAPH_ALGO_HPP
#define VKPP_GRAPH_ALGO_HPP

#include "relation.hpp"

#include <iostream>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace vkpp_rg::executor 
{

template <typename _derived, typename _vertex_id_t, typename _edge_t> 
class graph_algo 
{
private:
  const _derived *get() const { return static_cast<const _derived *>(this); }

public:
  void write_graph_viz(std::ostream &out, auto &&vertex_name, 
                       auto &&edge_label) const 
  {
    out << "digraph{" << std::endl;
    for (auto vertex : get()->get_vertices())
      out << '\"' << vertex_name(vertex) << "\";" << std::endl;
    
    for (auto [from, to, e, id] : get()->get_edges()) 
    {
      out << '\"' << vertex_name(from) << "\"->\"" 
                  << vertex_name(to) << "\"[label=\"" 
                  << edge_label(e) << "\"];"
          << std::endl;
    }

    out << "}" << std::endl;
  }

  struct kahn_topological_sort_result_t 
  {
    std::vector<_vertex_id_t> sorted;
    bool is_dag;
  };

  kahn_topological_sort_result_t kahn_topological_sort() const 
  {
    std::vector<_vertex_id_t> sorted;

    std::unordered_map<_vertex_id_t, std::size_t> in_degrees;
    std::size_t vertex_count = 0;
    for (auto vertex : get()->get_vertices()) 
    {
      in_degrees[vertex] = 0;
      ++vertex_count;
    }
    sorted.reserve(vertex_count);

    for (auto [_, to, _1, _2] : get()->get_edges())
      ++in_degrees[to];

    std::queue<_vertex_id_t> queue;
    for (auto [vert, in_deg] : in_degrees)
      if (in_deg == 0)
        queue.push(vert);

    while (!queue.empty()) 
    {
      _vertex_id_t vertex = queue.front();
      sorted.push_back(vertex);
      queue.pop();

      for (auto [to, _, _1] : get()->get_out_edges(vertex)) 
      {
        if (--in_degrees[to] == 0)
          queue.push(to);
      }
    }

    bool is_dag = sorted.size() == vertex_count;
    return 
    {
      .sorted = std::move(sorted),
      .is_dag = is_dag,
    };
  }

  struct find_trees_result_t 
  {
    std::vector<_vertex_id_t> roots;
    bool is_forest;
  };

  find_trees_result_t find_trees(auto &&visitor) const 
  {
    std::vector<_vertex_id_t> roots;
    std::unordered_set<_vertex_id_t> visit_set;

    const auto visit_tree = [&](_vertex_id_t root) -> bool 
    {
      const auto visit_tree_impl = [&](_vertex_id_t vertex, 
                                       auto &&visit_tree_impl) -> bool 
      {
        if (visit_set.contains(vertex))
          return false;

        visit_set.insert(vertex);
        visitor(root, vertex);

        for (auto [to, _, _1] : get()->get_out_edges(vertex))
          if (visit_tree_impl(to, visit_tree_impl) == false)
            return false;

        return true;
      };
      return visit_tree_impl(root, visit_tree_impl);
    };

    std::size_t vertex_count = 0;
    for (auto vertex : get()->get_vertices()) 
    {
      ++vertex_count;

      auto in_edges = get()->get_in_edges(vertex);
      std::size_t in_degree = std::distance(in_edges.begin(), in_edges.end());

      if (in_degree == 0) 
      {
        roots.push_back(vertex);
        if (visit_tree(vertex) == false)
          return find_trees_result_t{.is_forest = false};
      }
    }

    if (visit_set.size() != vertex_count)
      return find_trees_result_t{.is_forest = false};

    return find_trees_result_t{
      .roots = std::move(roots),
      .is_forest = true,
    };
  }

  relation transitive_closure(auto &&get_vertex_topo_order, 
                              auto &&get_topo_order_vertex) const 
  {
    std::size_t vertex_count = 0;
    for (auto _ : get()->get_vertices())
      ++vertex_count;

    relation rel{vertex_count, vertex_count};

    for (std::size_t topo_order = vertex_count - 1; ~topo_order; --topo_order) 
    {
      for (auto [from, _, _1] : get()->get_in_edges(get_topo_order_vertex(topo_order))) 
      {
        std::size_t from_topo_order = get_vertex_topo_order(from);
        // assert(from_topo_order < topo_order)
        rel.add(from_topo_order, topo_order);   // from -> cur
        rel.apply(topo_order, from_topo_order); // forall x, cur -> x ==> from -> x
      }
    }

    return rel;
  }
};

} // namespace vkpp_rg::executor

#endif // VKPP_GRAPH_ALGO_HPP