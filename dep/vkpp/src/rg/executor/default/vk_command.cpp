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

#include "vk_command.hpp"

#include "../vk_helper.hpp"

#include <cassert>

namespace vkpp_rg_executor 
{

inline static state_t get_attachment_store_op_state(
    const resource_base *p_attachment, 
    VkAttachmentStoreOp vk_store_op) 
{
  auto vk_format = metadata::get_alloc_info(
    static_cast<const image_base *>(p_attachment)).vk_format;

  return {
    .stage_mask = vk_attachment_store_op_stages(vk_format),
    .access_mask = vk_attachment_store_op_accesses(vk_store_op, vk_format)
  };
}

inline static state_t get_attachment_load_op_state(
  const resource_base *p_attachment, 
  VkAttachmentLoadOp vk_load_op) 
{
  auto vk_format = metadata::get_alloc_info(
    static_cast<const image_base *>(p_attachment)).vk_format;
  
  return {
    .stage_mask = vk_attachment_load_op_stages(vk_format),
    .access_mask = vk_attachment_load_op_accesses(vk_load_op, vk_format)
  };
}

inline static state_t get_last_input_src_state(const resource_base *p_resource) 
{
  return get_src_state(schedule::get_last_inputs(p_resource));
}

inline static state_t get_last_input_src_state(
  const resource_base *p_resource, 
  VkAttachmentStoreOp vk_store_op) 
{
  state_t src_state = get_last_input_src_state(p_resource);

  // If LastInput is Attachment, add StoreOp States
  if (usage_is_attachment(schedule::get_last_inputs(p_resource)[0]->get_usage()))
    src_state |= get_attachment_store_op_state(p_resource, vk_store_op);
  return src_state;
}

inline static state_t get_last_input_validate_src_state(const resource_base *p_resource)
{
  return get_validate_src_state(schedule::get_last_inputs(p_resource));
}

inline static state_t get_last_input_validate_src_state(
  const resource_base *p_resource, 
  VkAttachmentStoreOp vk_store_op) 
{
  state_t src_state = get_last_input_validate_src_state(p_resource);

  // If LastInput is Attachment, add StoreOp Stages
  if (usage_is_attachment(schedule::get_last_inputs(p_resource)[0]->get_usage()))
    src_state.stage_mask |= get_attachment_store_op_state(p_resource, vk_store_op).stage_mask;
  
  return src_state;
}

class vk_command::builder 
{
private:
  struct subpass_pair_t 
  {
    uint32_t src_subpass, dst_subpass;
    inline auto operator<=>(const subpass_pair_t &r) const = default;
  };

  struct subpass_dependency_t 
  {
    VkPipelineStageFlags2 src_stage_mask{};
    VkAccessFlags2 src_access_mask{};
    VkPipelineStageFlags2 dst_stage_mask{};
    VkAccessFlags2 dst_access_mask{};
  };

  struct attachment_data_t 
  {
    VkImageLayout initial_layout{}, final_layout{};
    VkAttachmentLoadOp load_op{VK_ATTACHMENT_LOAD_OP_DONT_CARE};
    VkAttachmentStoreOp store_op{VK_ATTACHMENT_STORE_OP_NONE};
    bool may_alias{false};
    uint32_t id{};
    uint32_t first_subpass{}, last_subpass{};
  };

  struct pass_data_t 
  {
    std::span<const pass_base *const> subpasses; // pointed to subpasses in Schedule::PassGroup
    std::unordered_map<const resource_base *, barrier_t> prior_barriers;
    std::unordered_map<subpass_pair_t, subpass_dependency_t,
                       u32_pair_hash<subpass_pair_t, 
                                     &subpass_pair_t::src_subpass, 
                                     &subpass_pair_t::dst_subpass>>
      by_region_subpass_deps, subpass_deps;
    
    std::unordered_map<const image_base *, attachment_data_t> attachment_data_s;
  };

  std::vector<pass_data_t> m_pass_data_s;
  std::unordered_map<const resource_base *, barrier_t> m_post_barriers;

  void make_pass_data(const args_t &args) 
  {
    m_pass_data_s.reserve(args.timeline.get_pass_groups().size());
    
    for (const auto &pass_group : args.timeline.get_pass_groups()) 
    {
      m_pass_data_s.emplace_back();
      auto &pass_data = m_pass_data_s.back();
      pass_data.subpasses = pass_group.subpasses;
      // Push Internal Subpass Dependencies and Attachments
      for (const auto &subpass_dep : pass_group.subpass_deps) 
      {
        const pass_base *p_src_pass = dependency::get_input_pass(subpass_dep.p_src),
                        *p_dst_pass = dependency::get_input_pass(subpass_dep.p_dst);
        
        uint32_t src_subpass = schedule::get_u32_subpass_id(p_src_pass),
                 dst_subpass = schedule::get_u32_subpass_id(p_dst_pass);

        add_barrier(&pass_data.by_region_subpass_deps[{src_subpass, dst_subpass}],
                    get_src_state(subpass_dep.p_src), 
                    get_dst_state(subpass_dep.p_dst)
        );

        pass_data.attachment_data_s[subpass_dep.p_attachment];
      }
    }
  }

  inline pass_data_t *get_p_pass_data(const input_base *p_input) 
  {
    std::size_t group_id = schedule::get_group_id(dependency::get_input_pass(p_input)); 
    return &m_pass_data_s[group_id];
  }

  inline std::tuple<pass_data_t *, attachment_data_t *, uint32_t>
  get_p_pass_att_data(
    const resource_base *p_resource, 
    const std::span<const input_base *const> &inputs) 
  {
    if (usage_is_attachment(inputs[0]->get_usage())) 
    {
      assert(inputs.size() == 1);
      assert(p_resource->get_type() == resource_type::k_image);
      auto p_image = static_cast<const image_base *>(p_resource);
      auto p_pass_data = get_p_pass_data(inputs[0]);
      return {
        p_pass_data, 
        &p_pass_data->attachment_data_s[p_image],
        schedule::get_u32_subpass_id(dependency::get_input_pass(inputs[0]))
      };
    }
    return {nullptr, nullptr, VK_SUBPASS_EXTERNAL};
  }
  
  inline auto get_src_p_pass_att_data(const schedule::pass_barrier_t &pass_barrier) 
  {
    return get_p_pass_att_data(pass_barrier.p_resource, pass_barrier.src_s);
  }

  inline auto get_dst_p_pass_att_data(const schedule::pass_barrier_t &pass_barrier) 
  {
    return get_p_pass_att_data(pass_barrier.p_resource, pass_barrier.dst_s);
  }

  barrier_t *get_p_barrier_data(const schedule::pass_barrier_t &pass_barrier) 
  {
    if (pass_barrier.dst_s.empty())
      return &m_post_barriers[pass_barrier.p_resource];
    
    // It is guaranteed dst_s[0] has the smallest GroupID
    return &get_p_pass_data(
      pass_barrier.dst_s[0])->prior_barriers[pass_barrier.p_resource];
  }

  void add_local_barrier(const schedule::pass_barrier_t &pass_barrier) 
  {
    state_t src_state = get_src_state(pass_barrier.src_s), 
                      dst_state = get_dst_state(pass_barrier.dst_s);

    if (auto [_, p_src_att_data, _1] = get_src_p_pass_att_data(pass_barrier); p_src_att_data) 
    {
      p_src_att_data->store_op = VK_ATTACHMENT_STORE_OP_STORE;
      p_src_att_data->final_layout = usage_get_image_layout(pass_barrier.src_s[0]->get_usage());
      src_state |= get_attachment_store_op_state(pass_barrier.p_resource, VK_ATTACHMENT_STORE_OP_STORE);
    }

    if (auto [_, p_dst_att_data, _1] = get_dst_p_pass_att_data(pass_barrier); p_dst_att_data) 
    {
      p_dst_att_data->load_op = VK_ATTACHMENT_LOAD_OP_LOAD;
      p_dst_att_data->initial_layout = usage_get_image_layout(pass_barrier.dst_s[0]->get_usage());
      dst_state |= get_attachment_load_op_state(pass_barrier.p_resource, VK_ATTACHMENT_LOAD_OP_LOAD);
    }
    
    add_barrier(get_p_barrier_data(pass_barrier), src_state, dst_state);
  }

  void add_validate_barrier(
    const args_t &args, 
    const schedule::pass_barrier_t &pass_barrier, 
    VkAttachmentLoadOp load_op) 
  {
    std::vector<const resource_base *> alias_resources;
    for (const resource_base *p_resource : args.dep.get_root_resources()) 
    {
      if (args.dep.is_resource_less(p_resource, pass_barrier.p_resource) 
       && args.allocation.is_aliased(p_resource, pass_barrier.p_resource))
        alias_resources.push_back(p_resource);
    }

    state_t dst_state = get_dst_state(pass_barrier.dst_s);

    if (auto [p_dst_pass_data, p_dst_att_data, dst_subpass] = get_dst_p_pass_att_data(pass_barrier);
        p_dst_att_data) 
    {
      // Dst is a RenderPass, so no need for explicit layout transition
      // p_dst_att_data->initial_layout = VK_IMAGE_LAYOUT_UNDEFINED;
      dst_state |= get_attachment_load_op_state(pass_barrier.p_resource, load_op);
      p_dst_att_data->load_op = load_op;

      for (const resource_base *p_resource : alias_resources) 
      {
        subpass_dependency_t *p_subpass_dep;
        if (auto [p_src_pass_data, p_src_att_data, src_subpass] = get_p_pass_att_data(
          p_resource, schedule::get_last_inputs(p_resource));
          p_src_att_data && p_src_pass_data == p_dst_pass_data) 
        {
          // From the same RenderPass
          p_subpass_dep = &p_dst_pass_data->subpass_deps[{src_subpass, dst_subpass}];
          add_barrier(p_subpass_dep, get_last_input_validate_src_state(p_resource), dst_state);
        } 
        else 
        {
          // Not the same RenderPass
          p_subpass_dep = &p_dst_pass_data->subpass_deps[{VK_SUBPASS_EXTERNAL, dst_subpass}];
          add_barrier(
            p_subpass_dep, 
            get_last_input_validate_src_state(p_resource, VK_ATTACHMENT_STORE_OP_NONE),
            dst_state
          );
        }
      }
    } 
    else 
    {
      auto *p_barrier = get_p_barrier_data(pass_barrier);
      // Might need explicit initial image layout transition
      add_dst_barrier(p_barrier, dst_state);
      for (const resource_base *p_resource : alias_resources)
        add_src_barrier(p_barrier, get_last_input_validate_src_state(
          p_resource, VK_ATTACHMENT_STORE_OP_NONE));
    }
  }

  void add_input_barrier(
    const schedule::pass_barrier_t &pass_barrier, 
    const state_t &src_state,
    VkAttachmentLoadOp load_op) 
  {
    state_t dst_state = get_dst_state(pass_barrier.dst_s);

    if (auto [p_dst_pass_data, p_dst_att_data, dst_subpass] = get_dst_p_pass_att_data(pass_barrier);
        p_dst_att_data) 
    {
      dst_state |= get_attachment_load_op_state(pass_barrier.p_resource, load_op);
      p_dst_att_data->load_op = load_op; // Input ==> Load
      p_dst_att_data->initial_layout = src_state.layout;

      subpass_dependency_t *p_subpass_dep = &p_dst_pass_data->subpass_deps[
        {VK_SUBPASS_EXTERNAL, dst_subpass}
      ];
      
      add_barrier(p_subpass_dep, src_state, dst_state);
    } 
    else 
    {
      auto *p_barrier = get_p_barrier_data(pass_barrier);
      add_barrier(p_barrier, src_state, dst_state);
    }
  }

  void add_output_barrier(
    const schedule::pass_barrier_t &pass_barrier, 
    const state_t &dst_state) 
  {
    state_t src_state = get_src_state(pass_barrier.src_s);

    if (auto [p_src_pass_data, p_src_att_data, src_subpass] = get_src_p_pass_att_data(pass_barrier);
        p_src_att_data) 
    {
      VkAttachmentStoreOp store_op = dst_state.layout == VK_IMAGE_LAYOUT_UNDEFINED ? VK_ATTACHMENT_STORE_OP_NONE
                                                                                   : VK_ATTACHMENT_STORE_OP_STORE;
      src_state |= get_attachment_store_op_state(pass_barrier.p_resource, store_op);
      p_src_att_data->store_op = store_op;
      p_src_att_data->final_layout = dst_state.layout;

      subpass_dependency_t *p_subpass_dep = &p_src_pass_data->subpass_deps[{src_subpass, VK_SUBPASS_EXTERNAL}];
      add_barrier(p_subpass_dep, src_state, dst_state);
    } 
    else 
    {
      auto *p_barrier = get_p_barrier_data(pass_barrier);
      add_barrier(p_barrier, src_state, dst_state);
    }
  }

  void make_barriers(const args_t &args) 
  {
    const auto get_load_op = overloaded_t([](
      const attachment_image auto *p_att_image) 
    { 
      return p_att_image->get_load_op();
    },
    [](auto &&) { return VK_ATTACHMENT_LOAD_OP_DONT_CARE; });
    
    const auto get_ext_src = overloaded_t([](
      const external_resource auto *p_ext_resource) -> state_t 
    {
      switch (p_ext_resource->get_sync_type()) {
      case vkpp_rg::external_sync_type::k_last_frame:
        return schedule::is_ext_read_only(p_ext_resource)
          ? state_t{
            .layout = schedule::get_last_vk_layout(p_ext_resource)}
          : get_last_input_src_state(p_ext_resource, VK_ATTACHMENT_STORE_OP_STORE);
        case vkpp_rg::external_sync_type::k_custom:
          return {
            .stage_mask = p_ext_resource->get_src_pipeline_stages(),
            .access_mask = p_ext_resource->get_src_access_flags(),
            .layout = p_ext_resource->get_src_layout()
          };
        }
        return {};
      },
      [](auto &&) -> state_t { return {}; });
    
    const auto get_ext_dst = overloaded_t([](
      const external_resource auto *p_ext_resource) -> state_t 
    {
      switch (p_ext_resource->get_sync_type()) {
      case vkpp_rg::external_sync_type::k_last_frame:
        return {.layout = schedule::get_last_vk_layout(p_ext_resource)};
      
      case vkpp_rg::external_sync_type::k_custom:
        return {
          .stage_mask = p_ext_resource->get_dst_pipeline_stages(),
          .access_mask = p_ext_resource->get_dst_access_flags(),
          .layout = p_ext_resource->get_dst_layout()
        };
      }
      return {};
    },
    [](auto &&) -> state_t { return {}; });

    for (const auto &pass_barrier : args.timeline.get_pass_barriers()) 
    {
      switch (pass_barrier.type) 
      {
      case schedule::barrier_type::k_local:
        add_local_barrier(pass_barrier);
        break;
      
      case schedule::barrier_type::k_int_validate:
        add_validate_barrier(args, pass_barrier, 
                             pass_barrier.p_resource->visit(get_load_op));
        break;

      case schedule::barrier_type::k_ext_input:
        add_input_barrier(pass_barrier, 
                          pass_barrier.p_resource->visit(get_ext_src),
                          pass_barrier.p_resource->visit(get_load_op));
        break;
      case schedule::barrier_type::k_ext_output:
        add_output_barrier(pass_barrier, 
                           pass_barrier.p_resource->visit(get_ext_dst));
        break;
      }
    }
  }

  void finalize_attachments(const args_t &args) 
  {
    for (auto &pass_data : m_pass_data_s) 
    {
      auto &att_data_s = pass_data.attachment_data_s;
      
      // Assign Attachment ID
      for (uint32_t att_id = 0; auto &[_, att_data] : att_data_s)
        att_data.id = att_id++;

      // Assign First/Last Subpass
      for (auto &[p_image, att_data] : att_data_s) 
      {
        if (att_data.load_op == VK_ATTACHMENT_LOAD_OP_LOAD)
          att_data.first_subpass = 0;
        else 
        {
          assert(schedule::get_first_inputs(p_image).size() == 1 
              && schedule::get_group_id(dependency::get_input_pass(
                   schedule::get_first_inputs(p_image)[0])) ==
                     &pass_data - m_pass_data_s.data());
          
          // Attachment is first use during the RenderPass
          att_data.first_subpass = schedule::get_u32_subpass_id(
            dependency::get_input_pass(
              schedule::get_first_inputs(p_image)[0]));
        }

        if (att_data.store_op == VK_ATTACHMENT_STORE_OP_STORE)
          att_data.last_subpass = pass_data.subpasses.size();
        else 
        {
          assert(schedule::get_last_inputs(p_image).size() == 1 
              && schedule::get_group_id(
                   dependency::get_input_pass(schedule::get_last_inputs(p_image)[0])) ==
                     &pass_data - m_pass_data_s.data());
          
          // Attachment is not used after the RenderPass
          att_data.last_subpass = schedule::get_u32_subpass_id(
            dependency::get_input_pass(
              schedule::get_last_inputs(p_image)[0]));
        }
      }

      // Check Resource Aliasing
      for (auto l_it = att_data_s.begin(); l_it != att_data_s.end(); ++l_it) 
      {
        auto r_it = l_it;
        ++r_it;

        for (; r_it != att_data_s.end(); ++r_it) 
        {
          if (args.allocation.is_aliased(l_it->first, r_it->first))
            l_it->second.may_alias = r_it->second.may_alias = true;
        }
      }

      // Deal-with UNDEFINED final_layout
      for (auto &[p_image, att_data] : att_data_s)
        if (att_data.final_layout == VK_IMAGE_LAYOUT_UNDEFINED)
          att_data.final_layout = schedule::get_last_vk_layout(p_image);
    }
  }

  inline static void pop_barriers(
    const std::unordered_map<const resource_base *, barrier_t> &in,
    std::vector<barrier_cmd_t> *p_out) 
  {
    for (const auto &[p_resource, barrier] : in)
      if (is_valid_barrier(barrier)) 
      {
        p_out->push_back({.p_resource = p_resource});
        copy_barrier(barrier, &p_out->back());
      }
  };

  inline static void pop_pass(
    const vkpp::ptr<vkpp::device> &device_ptr, 
    const pass_data_t &in, pass_cmd_t *p_out);

  void pop_pass_commands(
    const vkpp::ptr<vkpp::device> &device_ptr, 
    vk_command *p_target) const 
  {
    p_target->m_pass_commands.reserve(m_pass_data_s.size());
    for (const auto &pass_data : m_pass_data_s) 
    {
      p_target->m_pass_commands.emplace_back();
      pop_pass(device_ptr, pass_data, &p_target->m_pass_commands.back());
    }
  }

public:
  inline explicit builder(const args_t &args) 
  {
    make_pass_data(args);
    make_barriers(args);
    finalize_attachments(args);
  }

  void pop_result(
    const vkpp::ptr<vkpp::device> &device_ptr, 
    vk_command *p_target) const 
  {
    pop_pass_commands(device_ptr, p_target);
    pop_barriers(m_post_barriers, &p_target->m_post_barriers);
  }
};

namespace pop_pass 
{

struct subpass_desciption_info_t 
{
  std::vector<VkAttachmentReference2> input_attachments, 
                                      color_attachments, 
                                      depth_attachments;
  
  std::vector<uint32_t> preserve_attachments;
};

} // namespace pop_pass

void vk_command::builder::pop_pass(
  const vkpp::ptr<vkpp::device> &device_ptr, 
  const pass_data_t &in, 
  pass_cmd_t *p_out) 
{
  pop_barriers(in.prior_barriers, &p_out->prior_barriers);
  p_out->subpasses = in.subpasses;

  // Skip if not RenderPass
  if (in.subpasses[0]->get_type() != pass_type::k_graphics)
    return;

  // Fill Attachment Image Data
  p_out->attachments.resize(in.attachment_data_s.size());
  for (const auto &[p_attachment, att_data] : in.attachment_data_s)
    p_out->attachments[att_data.id] = p_attachment;

  // Subpass Dependencies
  std::vector<VkSubpassDependency2> vk_subpass_dependencies;
  std::vector<VkMemoryBarrier2> vk_subpass_dep_barriers;
  {
    std::size_t subpass_dep_count = in.subpass_deps.size() + in.by_region_subpass_deps.size();
    vk_subpass_dependencies.reserve(subpass_dep_count);
    vk_subpass_dep_barriers.reserve(subpass_dep_count);
  }
  {
    const auto pop_subpass_deps = [&](const auto &subpass_deps, VkDependencyFlags dep_flags) 
    {
      for (const auto &[pair, dep] : subpass_deps)
        if (is_valid_barrier(dep)) 
        {
          vk_subpass_dep_barriers.push_back({VK_STRUCTURE_TYPE_MEMORY_BARRIER_2});
          VkMemoryBarrier2 &vk_barrier = vk_subpass_dep_barriers.back();
          copy_vk_barrier(dep, &vk_barrier);
          vk_subpass_dependencies.push_back({
            .sType = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2,
            .pNext = &vk_barrier,
            .srcSubpass = pair.src_subpass,
            .dstSubpass = pair.dst_subpass,
            .dependencyFlags = dep_flags
          });
        }
    };

    pop_subpass_deps(in.subpass_deps, 0);
    pop_subpass_deps(in.by_region_subpass_deps, VK_DEPENDENCY_BY_REGION_BIT);
  }

  // Attachment Descriptions
  std::vector<VkAttachmentDescription2> vk_attachment_descriptions;
  vk_attachment_descriptions.reserve(in.attachment_data_s.size());
  for (const auto &[p_image, att_data] : in.attachment_data_s) 
  {
    vk_attachment_descriptions.push_back({
      .sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2,
      .flags = att_data.may_alias ? VK_ATTACHMENT_DESCRIPTION_MAY_ALIAS_BIT : 0u,
      .format = metadata::get_alloc_info(p_image).vk_format,
      .samples = VK_SAMPLE_COUNT_1_BIT,
      .loadOp = att_data.load_op,
      .storeOp = att_data.store_op,
      .stencilLoadOp = att_data.load_op,
      .stencilStoreOp = att_data.store_op,
      .initialLayout = att_data.initial_layout,
      .finalLayout = att_data.final_layout,
    });

    if (att_data.load_op == VK_ATTACHMENT_LOAD_OP_CLEAR)
      p_out->has_clear_values = true;
  }

  // Subpass Description Info
  using pop_pass::subpass_desciption_info_t;
  std::vector<subpass_desciption_info_t> subpass_desc_infos(in.subpasses.size());

  for (uint32_t subpass = 0; subpass < in.subpasses.size(); ++subpass) 
  {
    const pass_base *p_pass = in.subpasses[subpass];
    auto &vk_desc = subpass_desc_infos[subpass];

    std::unordered_set<const image_base *> used_attachments;
    for (const input_base *p_input : dependency::get_pass_inputs(p_pass)) 
    {
      if (!usage_is_attachment(p_input->get_usage()))
        continue;

      assert(p_input->get_type() == resource_type::k_image);
      auto p_image_input = static_cast<const image_input *>(p_input);
      auto p_attachment = static_cast<const image_base *>(dependency::get_input_resource(p_input));
      assert(!used_attachments.contains(p_attachment));
      used_attachments.insert(p_attachment);

      auto &att_data = in.attachment_data_s.at(p_attachment);
      const auto push_vk_att_ref = [&](std::vector<VkAttachmentReference2> *p_vec, uint32_t index) 
      {
        if (index >= p_vec->size())
          p_vec->resize(index + 1, {
            .sType = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2,
            .attachment = VK_ATTACHMENT_UNUSED
          });
        
        auto &vk_ref = (*p_vec)[index];
        if (vk_ref.attachment != VK_ATTACHMENT_UNUSED)
          throw_error(error::dup_attachment_index_t{.key = p_input->get_global_key()});

        vk_ref.attachment = att_data.id;
        vk_ref.layout = usage_get_image_layout(p_input->get_usage());
        vk_ref.aspectMask = vk_image_aspect_flags_from_vk_format(
          metadata::get_alloc_info(p_attachment).vk_format);
      };

      if (usage_is_color_attachment(p_input->get_usage()))
        push_vk_att_ref(&vk_desc.color_attachments, *p_image_input->get_opt_attachment_index());
      else if (vkpp_rg::usage::k_input_attachment == p_input->get_usage())
        push_vk_att_ref(&vk_desc.input_attachments, *p_image_input->get_opt_attachment_index());
      else if (usage_is_depth_attachment(p_input->get_usage()))
        push_vk_att_ref(&vk_desc.depth_attachments, 0);
    }

    // Check Preserved Attachments
    for (const auto &[p_attachment, att_data] : in.attachment_data_s) 
    {
      if (used_attachments.contains(p_attachment))
        continue;

      if (att_data.first_subpass <= subpass && subpass <= att_data.last_subpass)
        vk_desc.preserve_attachments.push_back(att_data.id);
    }
  }

  // Subpass Descriptions
  std::vector<VkSubpassDescription2> vk_subpass_descriptions;
  vk_subpass_descriptions.reserve(subpass_desc_infos.size());
  for (auto &info : subpass_desc_infos)
    vk_subpass_descriptions.push_back({
      .sType = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2,
      .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
      .inputAttachmentCount = (uint32_t)info.input_attachments.size(),
      .pInputAttachments = info.input_attachments.data(),
      .colorAttachmentCount = (uint32_t)info.color_attachments.size(),
      .pColorAttachments = info.color_attachments.data(),
      .pDepthStencilAttachment = info.depth_attachments.empty() ? nullptr : info.depth_attachments.data(),
      .preserveAttachmentCount = (uint32_t)info.preserve_attachments.size(),
      .pPreserveAttachments = info.preserve_attachments.data(),
    });

  // Create RenderPass
  VkRenderPassCreateInfo2 render_pass_create_info = {
    .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2,
    .attachmentCount = (uint32_t)vk_attachment_descriptions.size(),
    .pAttachments = vk_attachment_descriptions.data(),
    .subpassCount = (uint32_t)vk_subpass_descriptions.size(),
    .pSubpasses = vk_subpass_descriptions.data(),
    .dependencyCount = (uint32_t)vk_subpass_dependencies.size(),
    .pDependencies = vk_subpass_dependencies.data(),
  };
  
  p_out->vk_render_pass = vkpp::render_pass::create(device_ptr, render_pass_create_info);

  // Create Imageless Framebuffer
  std::vector<VkFramebufferAttachmentImageInfo> vk_fb_att_image_infos;
  vk_fb_att_image_infos.reserve(in.attachment_data_s.size());
  std::vector<VkFormat> vk_att_formats;
  vk_att_formats.reserve(in.attachment_data_s.size());
  for (const auto &[p_attachment, att_data] : in.attachment_data_s) 
  {
    vk_att_formats.push_back(metadata::get_alloc_info(p_attachment).vk_format);
    const auto &size = metadata::get_view_info(p_attachment).size;
    auto extent = size.get_base_mip_extent();

    vk_fb_att_image_infos.push_back({
      .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_ATTACHMENT_IMAGE_INFO,
      .usage = metadata::get_alloc_info(p_attachment).vk_usages,
      .width = extent.width,
      .height = extent.height,
      .layerCount = size.get_array_layers(),
      .viewFormatCount = 1,
      .pViewFormats = &vk_att_formats.back(),
    });
  }
  
  const auto &area = metadata::get_pass_render_area(in.subpasses[0]);
  p_out->vk_framebuffer = vkpp::imageless_framebuffer::create(
    p_out->vk_render_pass, 
    vk_fb_att_image_infos, 
    area.extent, 
    area.layers);
}

vk_command vk_command::create(
  const vkpp::ptr<vkpp::device> &device_ptr, 
  const args_t &args) 
{
  args.col.clear_info(&pass_info_t::vk_command);

  vk_command command = {};
  builder builder{args};
  builder.pop_result(device_ptr, &command);
  return command;
}

} // namespace vkpp_rg_executor