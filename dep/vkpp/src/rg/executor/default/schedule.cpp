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

#include "schedule.hpp"

#include <algorithm>
#include <cassert>

namespace vkpp_rg_executor 
{

schedule schedule::create(const args_t &args) 
{
  args.col.clear_info(
    &pass_info_t::schedule, 
    &resource_info_t::schedule);

  schedule s = {};
  s.make_pass_groups(args, merge_passes(args));
  s.make_barriers(args);
  finalize_last_inputs(args);
  s.make_output_barriers(args);
  s.check_ext_read_only(args);
  return s;
}

inline static bool is_image_read_grouped(
  const input_base *p_l, const input_base *p_r) 
{
  vkpp_rg::usage ul = p_l->get_usage(), ur = p_r->get_usage();
 
  return !usage_is_attachment(ul) && !usage_is_attachment(ur) 
       && usage_get_image_layout(ul) == usage_get_image_layout(ur);
}

inline static bool is_access_mergeable(
  const input_base *p_l, const input_base *p_r) 
{
  return usage_is_attachment(p_l->get_usage()) 
      && usage_is_attachment(p_r->get_usage()) 
      && dependency::get_input_resource(p_l) == dependency::get_input_resource(p_r);
  
  // Image Combine is not allowed to merge
}

std::vector<std::size_t> schedule::merge_passes(const args_t &args) 
{
  // Compute Merge Size

  // Calculate merge_size, Complexity: O(N + M)
  // merge_size == 0: The pass is not a graphics pass
  // merge_size == 1: The pass is a graphics pass, but can't be merged
  // merge_size >  1: The pass is a graphics pass, and it can be merged to a group of merge_size with the passes
  // before

  std::vector<std::size_t> merge_sizes(args.dep.get_pass_count());

  // Initial Merge Sizes
  merge_sizes[0] = args.dep.get_topo_id_pass(0)->get_type() == pass_type::k_graphics;

  for (std::size_t i = 1; i < args.dep.get_pass_count(); ++i) 
  {
    const pass_base *p_pass = args.dep.get_topo_id_pass(i);
    if (p_pass->get_type() == pass_type::k_graphics) 
    {
      // Both are RenderPass and have equal RenderArea
      const pass_base *p_prev_pass = args.dep.get_topo_id_pass(i - 1);
      merge_sizes[i] = p_prev_pass->get_type() == pass_type::k_graphics 
                    && metadata::get_pass_render_area(p_pass) == metadata::get_pass_render_area(p_prev_pass)
                       ? merge_sizes[i - 1] + 1
                       : 1;
    } 
    else
      merge_sizes[i] = 0;
  }

  // Exclude nullptr Pass
  const auto node_filter = [](const pass_base *p_pass) -> bool 
  { 
    return p_pass; 
  };
  
  auto barrier_view = args.dep.get_pass_graph().make_view(
    node_filter, 
    dependency::k_pass_edge_filter<dependency::pass_edge_type::k_barrier>
  );

  auto image_read_view = args.dep.get_pass_graph().make_view(
    node_filter, 
    dependency::k_pass_edge_filter<dependency::pass_edge_type::k_image_read>
  );

  for (std::size_t i = 0; i < args.dep.get_pass_count(); ++i) 
  {
    if (i == 0)
      continue;

    const pass_base *p_pass = args.dep.get_topo_id_pass(i);
    std::size_t &size = merge_sizes[i];

    for (auto [from, e, _] : barrier_view.get_in_edges(p_pass)) 
    {
      std::size_t from_topo_id = dependency::get_pass_topo_id(from);
      if (is_access_mergeable(e.opt_p_src_input, e.p_dst_input))
        size = std::min(size, i - from_topo_id + merge_sizes[from_topo_id]);
      else
        size = std::min(size, i - from_topo_id);
    }
    
    for (auto [from, e, _] : image_read_view.get_in_edges(p_pass)) 
    {
      std::size_t from_topo_id = dependency::get_pass_topo_id(from);
      if (is_access_mergeable(e.opt_p_src_input, e.p_dst_input) 
        ||is_image_read_grouped(e.opt_p_src_input, e.p_dst_input))
        // Image Reads with same Usage can merge into the same RenderPass
        size = std::min(size, i - from_topo_id + merge_sizes[from_topo_id]);
      else
        size = std::min(size, i - from_topo_id);
    }
  }

  // Regularize Merge Sizes
  for (std::size_t i = 0, prev_size = 0; i < args.dep.get_pass_count(); ++i) 
  {
    const pass_base *p_pass = args.dep.get_topo_id_pass(i);
    auto &size = merge_sizes[i];
    if (size > prev_size)
      size = prev_size + 1;
    else
      size = p_pass->get_type() == pass_type::k_graphics ? 1 : 0;

    prev_size = size;
  }

  return merge_sizes;
}

void schedule::make_pass_groups(const args_t &args, 
                                const std::vector<std::size_t> &merge_sizes) 
{
  for (std::size_t topo_id = 0; const pass_base *p_pass : args.dep.get_passes()) 
  {
    std::size_t merge_size = merge_sizes[topo_id];
    if (merge_size <= 1) 
    {
      get_sched_info(p_pass).group_id = m_pass_groups.size();
      get_sched_info(p_pass).subpass_id = 0;
      m_pass_groups.emplace_back();
    } 
    else 
    {
      get_sched_info(p_pass).group_id = m_pass_groups.size() - 1;
      get_sched_info(p_pass).subpass_id = merge_size - 1;
    }
    m_pass_groups.back().subpasses.push_back(p_pass);

    ++topo_id;
  }
}

schedule::barrier_type schedule::get_valid_barrier_type(
  const resource_base *p_valid_resource) 
{
  switch (p_valid_resource->get_state()) 
  {
  case resource_state::k_external:
    return barrier_type::k_ext_input;
  default:
    return barrier_type::k_int_validate;
  }
}

void schedule::push_wrw_barriers(
  const args_t &args, 
  const resource_base *p_resource, 
  const input_base *p_write,
  std::span<const input_base *> reads, 
  const input_base *p_next_write) 
{
  assert(!reads.empty());

  auto write_span = p_write ? std::span<const input_base *const>{&p_write, 1} 
                            : std::span<const input_base *const>{};
  
  auto next_write_span = p_next_write ? std::span<const input_base *const>{&p_next_write, 1} 
                                      : std::span<const input_base *const>{};

  std::ranges::sort(reads, [&](auto l_read, auto r_read) 
  {
    return dependency::get_pass_topo_id(dependency::get_input_pass(l_read)) <
           dependency::get_pass_topo_id(dependency::get_input_pass(r_read));
  });

  if (p_resource->get_type() == resource_type::k_buffer) 
  {
    push_read_barrier(args, p_resource, write_span, reads);
    push_read_barrier(args, p_resource, reads, next_write_span);
  } 
  else 
  {
    std::span<const input_base *const> prev_span = write_span;
    for (std::size_t i = 0; i < reads.size();) 
    {
      std::size_t j = i + 1;
      while (j < reads.size() && is_image_read_grouped(reads[j - 1], reads[j]))
        ++j;

      std::span<const input_base *const> span = {
        reads.data() + i, 
        reads.data() + j
      };
      
      push_read_barrier(args, p_resource, prev_span, span);
      prev_span = span;

      i = j;
    }
    push_read_barrier(args, p_resource, prev_span, next_write_span);
  }
}

// Push a Barrier including read accesses
void schedule::push_read_barrier(
  const args_t &args, 
  const resource_base *p_resource,
  std::span<const input_base *const> src_s, 
  std::span<const input_base *const> dst_s) 
{
  if (dst_s.empty())
    return;

  bool validate = src_s.empty();

  update_last_inputs(p_resource, dst_s);

  if (validate)
    update_first_inputs(p_resource, dst_s);

  if (std::size_t group; !src_s.empty() 
    && (group = get_group_id(
      dependency::get_input_pass(src_s[0]))) == get_group_id(dependency::get_input_pass(dst_s[0]))) 
  {
    // Subpass Barrier
    assert(src_s.size() == 1 && dst_s.size() == 1);
    assert(usage_is_attachment(
      src_s[0]->get_usage()) && usage_is_attachment(dst_s[0]->get_usage()));
    
    m_pass_groups[group].subpass_deps.push_back(subpass_barrier_t{
        .p_attachment = static_cast<const image_base *>(p_resource),
        .p_src = src_s[0],
        .p_dst = dst_s[0],
    });
  } 
  else 
  {
    // Ignore Write-after-Read barriers when p_next_write is null
    m_pass_barriers.push_back({
      .p_resource = p_resource,
      .src_s = std::vector<const input_base *>{src_s.begin(), src_s.end()},
      .dst_s = std::vector<const input_base *>{dst_s.begin(), dst_s.end()},
      .type = validate ? get_valid_barrier_type(p_resource) : barrier_type::k_local
    });
  }
}

// Push a Write-Only Barrier
void schedule::push_write_barrier(
  const args_t &args, 
  const resource_base *p_resource, 
  const input_base *p_write,
  const input_base *p_next_write) 
{
  if (p_next_write == nullptr)
    return;

  bool validate = p_write == nullptr;

  // Update resource info
  update_last_inputs(p_resource, {&p_next_write, 1});
  if (validate)
    update_first_inputs(p_resource, {&p_next_write, 1});

  if (std::size_t group; p_write 
    && (group = get_group_id(
      dependency::get_input_pass(p_write))) == get_group_id(
        dependency::get_input_pass(p_next_write))) 
  {
    // Subpass Barrier
    assert(p_resource->get_type() == resource_type::k_image 
        && usage_is_attachment(p_write->get_usage()) 
        && usage_is_attachment(p_next_write->get_usage()));

    m_pass_groups[group].subpass_deps.push_back(subpass_barrier_t{
        .p_attachment = static_cast<const image_base *>(p_resource),
        .p_src = p_write,
        .p_dst = p_next_write,
    });
  } 
  else 
  {
    m_pass_barriers.push_back({
        .p_resource = p_resource,
        .src_s = validate ? std::vector<const input_base *>{} 
                          : std::vector<const input_base *>{p_write},
        .dst_s = {p_next_write},
        .type = validate ? get_valid_barrier_type(p_resource) : barrier_type::k_local,
    });
  }
}

namespace make_barriers 
{

struct read_info_t 
{
  std::vector<const input_base *> reads;
  const input_base *p_next_write{};
};

} // namespace make_barriers

void schedule::make_barriers(const schedule::args_t &args) 
{
  using make_barriers::read_info_t;

  std::unordered_map<const input_base *, read_info_t> local_reads;
  std::unordered_map<const resource_base *, read_info_t> valid_reads;

  // Fetch p_next_write from Indirect WAW Graph, set to local_reads and valid_reads
  auto indirect_waw_view = args.dep.get_pass_graph().make_view(
    dependency::k_any_filter, 
    dependency::k_pass_edge_filter<dependency::pass_edge_type::k_indirect_waw>
  );

  for (auto [from, to, e, _] : indirect_waw_view.get_edges()) 
  {
    read_info_t &info = from == nullptr ? valid_reads[e.p_resource] 
                                        : local_reads[e.opt_p_src_input];
    info.p_next_write = e.p_dst_input;
  }
  // Write-After-Write or Write validation Barriers are directly added, WAR and RAW Barriers are remained to be
  // processed (push to local_reads and valid_reads)
  auto barrier_view = args.dep.get_pass_graph().make_view(
    dependency::k_any_filter, 
    dependency::k_pass_edge_filter<dependency::pass_edge_type::k_barrier>
  );

  for (auto [from, to, e, _] : barrier_view.get_edges()) 
  {
    // from == nullptr <==> Validation
    if (from == nullptr) 
    {
      auto [_, p_dst_input, p_resource, _1] = e;
      // Not Local Dependency, should be Valid / LFValid / ExtValid
      bool dst_write = !usage_is_read_only(p_dst_input->get_usage());
      if (dst_write)
        // Write Validation, push directly
        push_write_barrier(args, p_resource, nullptr, p_dst_input);
      else
        // Read Validation, push to Valid Read Edges
        valid_reads[p_resource].reads.push_back(p_dst_input);
    } 
    else 
    {
      auto [p_src_input, p_dst_input, p_resource, _1] = e;
      bool src_write = !usage_is_read_only(p_src_input->get_usage()),
           dst_write = !usage_is_read_only(p_dst_input->get_usage());
      
      assert(src_write || dst_write); // Should have a write access
      if (src_write && dst_write)
        // Both are write access, push directly
        push_write_barrier(args, p_resource, p_src_input, p_dst_input);
      else if (src_write)
        // Read after Write, push to RAW edges
        local_reads[p_src_input].reads.push_back(p_dst_input);
    }
  }
  // Push barriers with read accesses
  for (auto &[p_input, read_info] : local_reads) 
  {
    auto p_resource = dependency::get_input_resource(p_input);
    push_wrw_barriers(args, p_resource, p_input, read_info.reads, read_info.p_next_write);
  }
  
  for (auto &[p_resource, read_info] : valid_reads)
    push_wrw_barriers(args, p_resource, nullptr, read_info.reads, read_info.p_next_write);
}

void schedule::update_first_inputs(
  const resource_base *p_resource, 
  std::span<const input_base *const> accesses) 
{
  assert(get_sched_info(p_resource).first_inputs.empty());
  
  get_sched_info(p_resource).first_inputs = {accesses.begin(), accesses.end()};
}

void schedule::update_last_inputs(
  const resource_base *p_resource, 
  std::span<const input_base *const> accesses)
{
  const auto get_input_topo = [](const auto *p_input) 
  {
    return dependency::get_pass_topo_id(dependency::get_input_pass(p_input));
  };

  p_resource = dependency::get_root_resource(p_resource);
  
  auto &last_accesses = get_sched_info(p_resource).last_inputs;
  if (last_accesses.empty() 
   || get_input_topo(last_accesses[0]) < get_input_topo(accesses[0])) 
  {
    last_accesses.resize(accesses.size());
    std::ranges::copy(accesses, last_accesses.begin());
  }
}

void schedule::finalize_last_inputs(const schedule::args_t &args) 
{
  for (const resource_base *p_resource : args.dep.get_resources()) 
  {
    if (dependency::is_root_resource(p_resource)) 
    {
      // Check whether Last Inputs are on the root resource
      for (const input_base *p_input : get_sched_info(p_resource).last_inputs)
        if (dependency::get_input_resource(p_input) != p_resource)
          throw_error(error::resource_last_input_not_root{.key = p_resource->get_global_key()});
    } 
    else 
    {
      get_sched_info(p_resource).last_inputs = get_sched_info(
        dependency::get_root_resource(p_resource)).last_inputs;
    }
  }
}

void schedule::make_output_barriers(const args_t &args) 
{
  // External Resources
  for (const resource_base *p_resource : args.meta.get_ext_resources())
    m_pass_barriers.push_back({
      .p_resource = p_resource,
      .src_s = get_sched_info(p_resource).last_inputs,
      .dst_s = {},
      .type = barrier_type::k_ext_output
    });
}

void schedule::check_ext_read_only(const schedule::args_t &args) 
{
  for (const pass_base *p_pass : args.dep.get_passes())
    for (const input_base *p_input : dependency::get_pass_inputs(p_pass)) 
    {
      auto usage = p_input->get_usage();
      const resource_base *p_resource = dependency::get_input_resource(p_input);
      // Attachment and Layout Transition means implicit Writes
      if (!usage_is_read_only(usage) || usage_is_attachment(usage) 
        || usage_get_image_layout(usage) != usage_get_image_layout(
             get_last_inputs(p_resource)[0]->get_usage())) 
      {
        // Set ext_read_only flag, only valid for External Resources
        get_sched_info(p_resource).ext_read_only = false;
      }
    }
}

} // namespace vkpp_rg_executor