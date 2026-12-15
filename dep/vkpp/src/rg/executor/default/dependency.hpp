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

#ifndef VKPP_RG_EXE_DEFAULT_GRAPH_HPP
#define VKPP_RG_EXE_DEFAULT_GRAPH_HPP

#include "../graph.hpp"
#include "collection.hpp"

#include <unordered_map>
#include <variant>

namespace vkpp_rg_executor 
{

using namespace vkpp_rg::interface;
using namespace vkpp_rg::executor;

class dependency 
{
public:
  struct args_t 
  {
    const render_graph_base &render_graph;
    const collection &col;
  };

  enum class pass_edge_type { k_barrier, k_indirect_waw, k_image_read };
  
  struct pass_edge_t 
  {
    const input_base *opt_p_src_input{}, *p_dst_input{};
    const resource_base *p_resource{};
    pass_edge_type type{pass_edge_type::k_barrier};
  };

  struct resource_edge_t {};

private:
  graph<const pass_base *, pass_edge_t> m_pass_graph;
  graph<const resource_base *, resource_edge_t> m_resource_graph;
  std::vector<const pass_base *> m_passes;
  std::vector<const resource_base *> m_resources, m_root_resources;

  relation m_pass_relation, m_resource_relation;

  void traverse_pass(const args_t &args, const pass_base *p_pass);
  
  const input_base *traverse_output_alias(
    const dependency::args_t &args, 
    const output_alias auto &output_alias);
  
  void add_war_edges(); // Write-After-Read Edges
  
  void sort_passes();
  
  void tag_resources(const args_t &args);
  
  void get_pass_relation();
  
  void get_resource_relation();
  
  void add_image_read_edges(); // Edges for scheduler

  static auto &get_dep_info(const pass_base *p_pass) 
  { 
    return get_pass_info(p_pass).dependency; 
  }
  
  static auto &get_dep_info(const input_base *p_input) 
  { 
    return get_input_info(p_input).dependency; 
  }
  
  static auto &get_dep_info(const resource_base *p_resource) 
  { 
    return get_resource_info(p_resource).dependency; 
  }

public:
  static dependency create(const args_t &args);

  template <pass_edge_type... _types>
  inline static const auto k_pass_edge_filter = [](const auto &e) 
  { 
    return ((e.type == _types) || ...); 
  };

  inline static const auto k_any_filter = [](auto &&) { return true; };

  // Graph
  inline const auto &get_resource_graph() const { return m_resource_graph; }
  
  inline const auto &get_pass_graph() const { return m_pass_graph; }

  // Input
  static const resource_base *get_input_resource(const input_base *p_input) 
  { 
    return get_dep_info(p_input).p_resource; 
  }
  
  static const pass_base *get_input_pass(const input_base *p_input) 
  { 
    return get_dep_info(p_input).p_pass; 
  }
  
  static std::vector<const input_base *> &get_pass_inputs(
    const pass_base *p_pass) 
  { 
    return get_dep_info(p_pass).inputs; 
  }

  // Counts
  inline std::size_t get_pass_count() const { return m_passes.size(); }
  
  inline std::size_t get_root_resource_count() const 
  { 
    return m_root_resources.size(); 
  }

  // Topological Ordered ID for Passes
  static std::size_t get_pass_topo_id(const pass_base *p_pass) 
  { 
    return get_pass_info(p_pass).dependency.topo_id; 
  }

  const pass_base *get_topo_id_pass(std::size_t topo_order) const 
  { 
    return m_passes[topo_order]; 
  }
  
  const auto &get_passes() const { return m_passes; }

  // Root ID for Resources
  static std::size_t get_resource_root_id(const resource_base *p_resource) 
  { 
    return get_dep_info(p_resource).root_id; 
  }

  const resource_base *get_root_id_resource(std::size_t root_id) const 
  { 
    return m_root_resources[root_id]; 
  }
  
  const auto &get_root_resources() const 
  { 
    return m_root_resources; 
  }
  
  const auto &get_resources() const { return m_resources; }

  // Resource Pointers
  static const resource_base *get_root_resource(const resource_base *p_resource) 
  {
    return get_dep_info(p_resource).p_root_resource;
  }

  static const image_base *get_root_resource(const image_base *p_resource) 
  {
    return static_cast<const image_base *>(get_dep_info(p_resource).p_root_resource);
  }

  static const buffer_base *get_root_resource(const buffer_base *p_resource) 
  {
    return static_cast<const buffer_base *>(get_dep_info(p_resource).p_root_resource);
  }

  static bool is_root_resource(const resource_base *p_resource) 
  {
    return get_dep_info(p_resource).p_root_resource == p_resource;
  }

  // Relations
  inline bool is_pass_less(std::size_t topo_id_l, std::size_t topo_id_r) const 
  {
    return m_pass_relation.get(topo_id_l, topo_id_r);
  }

  inline bool is_pass_less(const pass_base *p_l, const pass_base *p_r) const 
  {
    return is_pass_less(get_pass_topo_id(p_l), get_pass_topo_id(p_r));
  }

  inline bool is_resource_less(std::size_t root_id_l, std::size_t root_id_r) const 
  {
    return m_resource_relation.get(root_id_l, root_id_r);
  }

  inline bool is_resource_less(const resource_base *p_l, 
                               const resource_base *p_r) const 
  {
    return is_resource_less(get_resource_root_id(p_l), 
                            get_resource_root_id(p_r));
  }
  
  inline bool is_resource_conflicted(std::size_t root_id_0, 
                                     std::size_t root_id_1) const 
  {
    return !is_resource_less(root_id_0, root_id_1) 
        && !is_resource_less(root_id_1, root_id_0);
  }

  inline bool is_resource_conflicted(const resource_base *p_0, 
                                     const resource_base *p_1) const 
  {
    return is_resource_conflicted(get_resource_root_id(p_0), 
                                  get_resource_root_id(p_1));
  }
};

} // namespace vkpp_rg_executor

#endif // VKPP_GRAPH_HPP