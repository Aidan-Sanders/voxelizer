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

#include "dependency.hpp"

#include <algorithm>

namespace vkpp_rg_executor 
{

dependency dependency::create(const args_t &args) 
{
  args.col.clear_info(
    &pass_info_t::dependency, 
    &input_info_t::dependency, 
    &resource_info_t::dependency
  );

  dependency g = {};

  for (const auto &it : args.render_graph.get_result_pool_data())
    it.second.visit([&](const auto *p_alias) 
    { 
      g.traverse_output_alias(args, *p_alias);
    });

  g.tag_resources(args);

  g.add_war_edges();
  g.sort_passes();

  // Less Relation: pass or resource is used totally prior than another pass or resource
  g.get_pass_relation();
  g.get_resource_relation();

  // For scheduler
  g.add_image_read_edges();

  return g;
}

const input_base *dependency::traverse_output_alias(
  const dependency::args_t &args, const output_alias auto &output_alias) 
{
  const pass_base *p_src_pass = args.col.find_pass(output_alias.get_source_pass_key());
  const input_base *p_src_input = args.col.find_input(output_alias.get_source_key());
  traverse_pass(args, p_src_pass);
  return p_src_input;
}

void dependency::traverse_pass(const args_t &args, const pass_base *p_pass) 
{
  if (m_pass_graph.has_vertex(p_pass))
    return;
  m_pass_graph.add_vertex(p_pass);

  const auto pass_visitor = [&](const pass_with_input auto *p_pass) 
  {
    for (const auto &it : p_pass->get_input_pool_data()) 
    {
      const input_base *p_input = it.second.template get<input_base>();
      get_dep_info(p_input).p_pass = p_pass;
      get_dep_info(p_pass).inputs.push_back(p_input);

      p_input->get_input_alias().visit(overloaded_t(
        [&](const output_alias auto *p_output_alias) 
        {
          const input_base *p_src_input = traverse_output_alias(args, *p_output_alias);
          const pass_base *p_src_pass = get_dep_info(p_src_input).p_pass;
          const resource_base *p_resource = get_dep_info(p_src_input).p_resource;

          // This means p_src_pass is present in the stack, so a cycle exists
          if (!p_resource)
            throw_error(error::pass_not_dag_t{});

            get_dep_info(p_input).p_resource = p_resource;

            m_pass_graph.add_edge(p_src_pass, p_pass, 
                                  pass_edge_t{p_src_input, p_input, p_resource});
          },
          [&](const raw_alias auto *p_raw_alias) 
          {
            const resource_base *p_resource = args.col.find_resource(
              p_raw_alias->get_source_key()
            );
            m_resource_graph.add_vertex(p_resource);
            get_dep_info(p_input).p_resource = p_resource;

            p_resource->visit(overloaded_t(
              [&](const combined_resource auto *p_combined_resource) 
              {
                for (const output_alias auto &src_alias : p_combined_resource->get_sub_aliases()) 
                {
                  const input_base *p_src_input = traverse_output_alias(args, src_alias);
                  const pass_base *p_src_pass = get_dep_info(p_src_input).p_pass;
                  const resource_base *p_sub_resource = get_dep_info(p_src_input).p_resource;

                  // This means p_src_pass is present in the stack, so a cycle exists
                  if (!p_sub_resource)
                    throw_error(error::pass_not_dag_t{});

                    m_pass_graph.add_edge(p_src_pass, p_pass,
                                          pass_edge_t{
                                            p_src_input, 
                                            p_input, 
                                            p_sub_resource
                                          });

                    m_resource_graph.add_edge(p_resource, p_sub_resource, {});
                  }
                },
                [&](auto &&) 
                {
                  m_pass_graph.add_edge(nullptr, p_pass, 
                                        pass_edge_t{nullptr, p_input, p_resource});
                }
              )
            );
          }
        )
      );
    }
  };

  p_pass->visit(overloaded_t(pass_visitor, [](auto &&) {}));
}

struct access_edge_info_t 
{
  std::vector<std::size_t> reads;
  std::optional<std::size_t> opt_write;
};

void dependency::add_war_edges() 
{
  auto view = m_pass_graph.make_view(
    k_any_filter, 
    k_pass_edge_filter<pass_edge_type::k_barrier>
  );

  for (const pass_base *p_pass : view.get_vertices()) 
  {
    std::unordered_map<const resource_base *, access_edge_info_t> access_edges;

    for (auto [_, e, edge_id] : view.get_out_edges(p_pass)) 
    {
      auto &info = access_edges[e.p_resource];
      if (usage_is_read_only(e.p_dst_input->get_usage())) 
      {
        info.reads.push_back(edge_id);
      } 
      else 
      {
        // Forbid multiple writes
        if (info.opt_write)
          throw_error(error::multiple_write_t{
            .alias = e.p_dst_input->get_input_alias()
          });

        info.opt_write = edge_id;
      }
    }

    for (const auto &[p_resource, info] : access_edges) 
    {
      // If no writes or no reads, skip
      if (!info.opt_write || info.reads.empty())
        continue;

      std::size_t write_id = *info.opt_write;
      const input_base *p_write_dst = m_pass_graph.get_edge(write_id).p_dst_input;

      // Add edges from read to write
      for (std::size_t read_id : info.reads)
        m_pass_graph.add_edge(
          m_pass_graph.get_to_vertex(read_id), 
          m_pass_graph.get_to_vertex(write_id),
          pass_edge_t{
            .opt_p_src_input = m_pass_graph.get_edge(read_id).p_dst_input,
            .p_dst_input = p_write_dst,
            .p_resource = p_resource
          }
        );

      // Turn to Indirect WAW Edge
      m_pass_graph.get_edge(write_id).type = pass_edge_type::k_indirect_waw;
    }
  }
}

void dependency::sort_passes() 
{
  // Exclude nullptr Pass, use Barrier edges only
  auto view = m_pass_graph.make_view(
    [](const pass_base *p_pass) -> bool 
    { 
      return p_pass; 
    },
    k_pass_edge_filter<pass_edge_type::k_barrier>
  );

  auto kahn_result = view.kahn_topological_sort();

  if (!kahn_result.is_dag)
    throw_error(error::pass_not_dag_t{});

  // Assign topo-id to passes
  m_passes = std::move(kahn_result.sorted);
  for (std::size_t topo_id = 0; const pass_base *p_pass : m_passes)
    get_dep_info(p_pass).topo_id = topo_id++;
}

void dependency::tag_resources(const args_t &args)
{
  // Validate and Tag Resources
  for (const resource_base *p_resource : m_resource_graph.get_vertices()) 
  {
    p_resource->visit(overloaded_t(
      [&](const external_resource auto *p_resource) 
      {
        // External Resource should not have parent resource
        if (!m_resource_graph.get_in_edges(p_resource).empty())
          throw_error(error::resource_ext_parent_t{
            .key = p_resource->get_global_key()
          });
        },
        [](auto &&) {}));

    m_resources.push_back(p_resource);
  }

  // Resolve Resource Tree
  auto find_trees_result = m_resource_graph.find_trees(
    [](const resource_base *p_root, const resource_base *p_sub) 
    { 
      get_dep_info(p_sub).p_root_resource = p_root; 
    }
  );

  if (!find_trees_result.is_forest)
    throw_error(error::resource_not_tree{});

  m_root_resources = std::move(find_trees_result.roots);

  // Assign Root ID to resources
  for (std::size_t root_id = 0; const resource_base *p_root_resource : m_root_resources)
    get_dep_info(p_root_resource).root_id = root_id++;
  
  for (const resource_base *p_resource : m_resources)
    if (!is_root_resource(p_resource))
      get_dep_info(p_resource).root_id = get_dep_info(
        get_root_resource(p_resource)).root_id;
}

void dependency::get_pass_relation() 
{
  // Exclude nullptr Pass, use Barrier edges only
  auto view = m_pass_graph.make_view(
    [](const pass_base *p_pass) -> bool 
    { 
      return p_pass; 
    },
    k_pass_edge_filter<pass_edge_type::k_barrier>
  );

  m_pass_relation = view.transitive_closure(
    get_pass_topo_id, 
    [this](std::size_t topo_id) 
    { 
      return get_topo_id_pass(topo_id); 
    }
  );
}

void dependency::get_resource_relation() 
{
  relation resource_pass_access{get_root_resource_count(), get_pass_count()};
  // Tag access bits of root resources
  for (std::size_t topo_id = 0; const pass_base *p_pass : m_passes) 
  {
    for (const input_base *p_input : get_pass_inputs(p_pass))
      resource_pass_access.add(
        get_resource_root_id(
          get_input_resource(p_input)), topo_id);
    ++topo_id;
  }

  // Pass < Resource
  relation pass_resource_relation{get_pass_count(), get_root_resource_count()};
  for (std::size_t pass_topo_id = 0; pass_topo_id < get_pass_count(); ++pass_topo_id)
    for (std::size_t root_id = 0; root_id < get_root_resource_count(); ++root_id) 
    {
      // Pass < Resource <==> forall x in Resource Access Passes, Pass < x
      if (m_pass_relation.all(pass_topo_id, resource_pass_access.get_row_data(root_id)))
        pass_resource_relation.add(pass_topo_id, root_id);
    }

  // Resource > Pass
  relation resource_pass_relation = pass_resource_relation.get_inversed();

  // Resource < Resource
  m_resource_relation.reset(get_root_resource_count(), get_root_resource_count());
  for (std::size_t l_root_id = 0; l_root_id < get_root_resource_count(); ++l_root_id)
    for (std::size_t r_root_id = 0; r_root_id < get_root_resource_count(); ++r_root_id) {
      // Resource_L < Resource_R <==> forall x in Resource_L Access Passes, Resource_R > x
      if (resource_pass_relation.all(r_root_id, resource_pass_access.get_row_data(l_root_id)))
        m_resource_relation.add(l_root_id, r_root_id);
    }
}

void dependency::add_image_read_edges() 
{
  // Add extra image read edges, since multiple reads to the same image can break merging if, for example the first
  // (topo_id) reads as Input attachment and the second reads as Sampler

  // Only process Barrier & Image access Edges
  auto view = m_pass_graph.make_view(
    dependency::k_any_filter, 
    [](const dependency::pass_edge_t &e) -> bool 
    {
      return e.type == pass_edge_type::k_barrier 
          && e.p_resource->get_type() == resource_type::k_image;
    }
  );

  for (const pass_base *p_pass : view.get_vertices()) 
  {
    std::vector<std::size_t> out_edge_ids;
    for (auto [_, _1, edge_id] : view.get_out_edges(p_pass))
      out_edge_ids.push_back(edge_id);

    // Sort Output Edges with Topological Order of its 'To' Vertex
    std::ranges::sort(
      out_edge_ids, 
      [&](std::size_t l_edge_id, std::size_t r_edge_id) 
      {
        const pass_base *p_l_pass = m_pass_graph.get_to_vertex(l_edge_id),
                        *p_r_pass = m_pass_graph.get_to_vertex(r_edge_id);
      return dependency::get_pass_topo_id(p_l_pass) < dependency::get_pass_topo_id(p_r_pass);
    });

    std::unordered_map<const resource_base *, std::size_t> access_edges;

    for (std::size_t edge_id : out_edge_ids) 
    {
      const auto &e = m_pass_graph.get_edge(edge_id);
      const resource_base *p_resource = e.p_resource;

      auto it = access_edges.find(p_resource);
      if (it == access_edges.end())
        access_edges[p_resource] = edge_id;
      else 
      {
        std::size_t prev_edge_id = it->second;
        it->second = edge_id;

        const auto &prev_e = m_pass_graph.get_edge(prev_edge_id);
        m_pass_graph.add_edge(m_pass_graph.get_to_vertex(prev_edge_id), 
                              m_pass_graph.get_to_vertex(edge_id),
                              {
                                .opt_p_src_input = prev_e.p_dst_input,
                                .p_dst_input = e.p_dst_input,
                                .p_resource = p_resource,
                                .type = pass_edge_type::k_image_read
                              });
      }
    }
  }
}

} // namespace vkpp_rg_executor