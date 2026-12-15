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

#include "vk_descriptor.hpp"
#include "vk_runner.hpp" // For IsExtChanged

#include <list>
#include <vkpp/acceleration_structure.hpp>

namespace vkpp_rg_executor 
{

struct descriptor_writer_t 
{
  std::vector<VkWriteDescriptorSet> writes;
  std::list<VkWriteDescriptorSetAccelerationStructureKHR> as_writes;
  std::list<VkDescriptorImageInfo> image_infos;
  std::list<VkDescriptorBufferInfo> buffer_infos;

  inline void push_buffer_write(
    const vkpp::ptr<vkpp::descriptor_set> &set, 
    descriptor_index_t index,
    const buffer_view_t &buffer_view, 
    const input_base *p_input) 
  {
    VkDescriptorType descriptor_type = usage_get_descriptor_type(p_input->get_usage());
    if (descriptor_type == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR) {
      auto accel_struct = std::dynamic_pointer_cast<vkpp::acceleration_structure>(buffer_view.data);
      assert(accel_struct);
      as_writes.push_back({
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR,
        .accelerationStructureCount = 1,
        .pAccelerationStructures = &accel_struct->get_handle()
      });
      
      writes.push_back({
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = &as_writes.back(),
        .dstSet = set->get_handle(),
        .dstBinding = index.binding,
        .dstArrayElement = index.array_element,
        .descriptorCount = 1u,
        .descriptorType = descriptor_type
      });
    } 
    else 
    {
      buffer_infos.push_back({
        .buffer = buffer_view.buffer->get_handle(), 
        .offset = buffer_view.offset, 
        .range = buffer_view.size
      });
      
      writes.push_back({
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = set->get_handle(),
        .dstBinding = index.binding,
        .dstArrayElement = index.array_element,
        .descriptorCount = 1u,
        .descriptorType = descriptor_type,
        .pBufferInfo = &buffer_infos.back()
      });
    }
  }
  
  inline void push_image_write(
    const vkpp::ptr<vkpp::descriptor_set> &set, 
    descriptor_index_t index,
    const vkpp::ptr<vkpp::image_view> &image_view, 
    const input_base *p_input) 
  {
    image_infos.push_back({
      .imageView = image_view->get_handle(), 
      .imageLayout = usage_get_image_layout(p_input->get_usage())
    });
    writes.push_back({
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = set->get_handle(),
      .dstBinding = index.binding,
      .dstArrayElement = index.array_element,
      .descriptorCount = 1u,
      .descriptorType = usage_get_descriptor_type(p_input->get_usage()),
      .pImageInfo = &image_infos.back()
    });
  }
};

void vk_descriptor::collect_pass_bindings(const pass_base *p_pass) 
{
  for (const input_base *p_input : dependency::get_pass_inputs(p_pass)) {
    std::optional<descriptor_index_t> opt_index = p_input->get_opt_descriptor_index();
    if (!opt_index)
      continue;
    
    auto index = *opt_index;

    // Check whether the index exists
    if (get_desc_info(p_pass).bindings.contains(index))
      throw_error(error::dup_descriptor_index_t{.key = p_input->get_global_key()});
    
    get_desc_info(p_pass).bindings[index] = p_input;

    // External Bindings might need updates
    if (dependency::get_input_resource(p_input)->get_state() == resource_state::k_external)
      get_desc_info(p_pass).ext_bindings[index] = p_input;
  }
}

namespace create_vk_sets {

struct binding_info_t 
{
  VkDescriptorType type;
  VkShaderStageFlags shader_stages;
  inline auto operator<=>(const binding_info_t &) const = default;
};
} // namespace create_vk_sets

void vk_descriptor::create_vk_sets(const vk_descriptor::args_t &args) 
{
  using create_vk_sets::binding_info_t;

  // Pass with Descriptors
  auto desc_pass_range = args.dep.get_passes() | std::views::filter([](const pass_base *p_pass) 
  {
    return !get_desc_info(p_pass).bindings.empty();
  });

  // Count VkDescriptorType
  std::unordered_map<VkDescriptorType, uint32_t> vk_desc_type_counts;

  // Descriptor Set Layouts
  std::vector<vkpp::ptr<vkpp::descriptor_set_layout>> batch_vk_set_layouts;

  // Create Set Layouts, Fetch VkDescriptorType Counts
  for (const pass_base *p_pass : desc_pass_range) 
  {
    auto &desc_info = get_desc_info(p_pass);

    std::unordered_map<uint32_t, std::vector<const input_base *>> binding_array;

    for (auto [index, p_input] : desc_info.bindings) 
    {
      auto &array = binding_array[index.binding];
      if (array.size() <= index.array_element)
        array.resize(index.array_element + 1);
      
      array[index.array_element] = p_input;
    }

    std::vector<VkDescriptorSetLayoutBinding> layout_bindings;
    layout_bindings.reserve(binding_array.size());
    std::vector<std::vector<VkSampler>> immutable_samplers;

    for (const auto &[binding, array] : binding_array) 
    {
      // Get Type and ShaderStages of the Binding, also Validate
      if (array[0] == nullptr)
        throw_error(error::invalid_descriptor_array_t{
          .key = p_pass->get_global_key()
        });

      const auto get_binding_info = [](const input_base *p_input) -> binding_info_t 
      {
        return {
          usage_get_descriptor_type(p_input->get_usage()),
          vk_shader_stages_from_vk_pipeline_stages(p_input->get_pipeline_stages())
        };
      };

      auto [type, shader_stages] = get_binding_info(array[0]);
      for (const input_base *p_input : array)
        if (!p_input || get_binding_info(p_input) != binding_info_t{type, shader_stages})
          throw_error(error::invalid_descriptor_array_t{.key = p_pass->get_global_key()});

      // Update Descriptor Type Counts
      vk_desc_type_counts[type] += array.size();
      
      // Fetch Immutable Samplers
      VkSampler *p_immutable_samplers = nullptr;
      if (type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER 
       || type == VK_DESCRIPTOR_TYPE_SAMPLER) 
      {
        immutable_samplers.emplace_back(array.size());
        p_immutable_samplers = immutable_samplers.back().data();

        for (std::size_t i = 0; const input_base *p_input : array) 
        {
          assert(p_input->get_type() == resource_type::k_image);
          const auto &vk_sampler = static_cast<const image_input *>(p_input)->get_vk_sampler();
          p_immutable_samplers[i++] = vk_sampler 
                                    ? vk_sampler->get_handle() 
                                    : VK_NULL_HANDLE;
        }
      }
      // Push Bindings
      layout_bindings.push_back({.binding = binding,
                                 .descriptorType = type,
                                 .descriptorCount = (uint32_t)array.size(),
                                 .stageFlags = shader_stages,
                                 .pImmutableSamplers = p_immutable_samplers});
    }

    // Create Layout
    auto vk_layout = vkpp::descriptor_set_layout::create(m_device_ptr, layout_bindings);
    desc_info.vk_layout = vk_layout;

    // Push VkDescriptorLayouts for Batch Creation
    batch_vk_set_layouts.push_back(vk_layout);
  }

  if (batch_vk_set_layouts.empty())
    return;

  // Create Descriptor Pool
  vkpp::ptr<vkpp::descriptor_pool> vk_descriptor_pool;
  {
    std::vector<VkDescriptorPoolSize> pool_sizes;
    pool_sizes.reserve(vk_desc_type_counts.size());
    for (auto [type, count] : vk_desc_type_counts)
      pool_sizes.push_back({
        .type = type, 
        .descriptorCount = count
      });

    vk_descriptor_pool = vkpp::descriptor_pool::create(
      m_device_ptr, 
      args.dep.get_pass_count(), 
      pool_sizes);
  }

  // Create Descriptor Sets
  auto batch_vk_sets = vkpp::descriptor_set::create_multiple(vk_descriptor_pool, batch_vk_set_layouts);
  for (std::size_t counter = 0; const pass_base *p_pass : desc_pass_range) 
  {
    auto &desc_info = get_desc_info(p_pass);
    desc_info.vk_set = std::move(batch_vk_sets[counter++]);
  }
}

void vk_descriptor::vk_update_internal(std::span<const pass_base *const> passes) 
{
  descriptor_writer_t writer{};

  for (auto p_pass : passes) 
  {
    auto &desc_info = get_desc_info(p_pass);
    for (const auto &[index, p_input] : desc_info.bindings) 
    {
      // Capture index by value instead of by reference
      dependency::get_input_resource(p_input)->visit(overloaded_t(
        [&](const internal_image auto *p_int_image) 
        {
          writer.push_image_write(
            desc_info.vk_set, index, 
            vk_allocation::get_vk_image_view(p_int_image),
            p_input);
        },
        [&](const internal_buffer auto *p_int_buffer) 
        {
          writer.push_buffer_write(
            desc_info.vk_set, 
            index,
            p_int_buffer->get_buffer_view(), 
            p_input);
        },
        [](auto &&) {}));
    }
  }

  if (writer.writes.empty())
    return;

  vkUpdateDescriptorSets(
    m_device_ptr->get_handle(), 
    writer.writes.size(), 
    writer.writes.data(), 
    0, nullptr);
}

void vk_descriptor::vk_update_external(
  std::span<const pass_base *const> passes
) const 
{
  descriptor_writer_t writer{};

  for (auto p_pass : passes) 
  {
    auto &desc_info = get_desc_info(p_pass);
    for (const auto &[index, p_input] : desc_info.ext_bindings) 
    {
      const resource_base *p_resource = dependency::get_input_resource(p_input);
      if (!vk_runner::is_ext_changed(p_resource))
        continue;
      
      dependency::get_input_resource(p_input)->visit(overloaded_t(
        [&](const external_image_base *p_ext_image) 
        {
          writer.push_image_write(
            desc_info.vk_set, 
            index, 
            p_ext_image->get_vk_image_view(), 
            p_input);
        },
        [&](const external_buffer_base *p_ext_buffer) 
        {
          writer.push_buffer_write(
            desc_info.vk_set, 
            index,
            p_ext_buffer->get_buffer_view(), 
            p_input);
        },
        [](auto &&) {}));
    }
  }

  if (writer.writes.empty())
    return;

  vkUpdateDescriptorSets(
    m_device_ptr->get_handle(), 
    writer.writes.size(),
    writer.writes.data(), 
    0, nullptr);
}

vk_descriptor vk_descriptor::create(
const vkpp::ptr<vkpp::device> &device_ptr, 
const args_t &args) 
{
  args.col.clear_info(&pass_info_t::vk_descriptor);

  vk_descriptor vk_desc = {};
  vk_desc.m_device_ptr = device_ptr;
  for (const pass_base *p_pass : args.dep.get_passes())
    collect_pass_bindings(p_pass);
  
  vk_desc.create_vk_sets(args);
  vk_desc.vk_update_internal(args.dep.get_passes());
  return vk_desc;
}

} // namespace vkpp_rg_executor