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

#include <vkpp_rg/executor/executor.hpp>

#include "collection.hpp"
#include "dependency.hpp"
#include "metadata.hpp"
#include "schedule.hpp"
#include "vk_allocation.hpp"
#include "vk_command.hpp"
#include "vk_descriptor.hpp"
#include "vk_runner.hpp"

namespace vkpp_rg::executor 
{

enum compile_flag : uint8_t 
{
  k_collection = 1u,
  k_dependency = 2u,
  k_metadata = 4u,
  k_schedule = 8u,
  k_vk_allocation = 16u,
  k_vk_descriptor = 32u,
  k_vk_command = 64u,
};

using interface::overloaded_t;
using vkpp_rg_executor::collection;
using vkpp_rg_executor::dependency;
using vkpp_rg_executor::metadata;
using vkpp_rg_executor::schedule;
using vkpp_rg_executor::vk_allocation;
using vkpp_rg_executor::vk_command;
using vkpp_rg_executor::vk_descriptor;
using vkpp_rg_executor::vk_runner;

struct executor::compile_info_t 
{
  collection col;
  dependency dep;
  metadata meta;
  schedule timeline;
  vk_allocation allocation;
  vk_command command;
  vk_descriptor descriptor;
};

executor::executor(interface::parent_t parent) 
: interface::object_base(parent), 
  m_p_compile_info{new compile_info_t{}} {}

executor::~executor() { delete m_p_compile_info; }

void executor::on_event(interface::object_base *p_object, 
                        interface::event e) 
{
  using interface::event;
  switch (e) 
  {
  case event::k_pass_changed:
  case event::k_resource_changed:
  case event::k_input_changed:
    m_compile_flags |= k_collection;
    break;
  case event::k_result_changed:
    m_compile_flags |= k_dependency;
    break;
  case event::k_canvas_resized:
  case event::k_buffer_resized:
  case event::k_buffer_mapped_changed:
  case event::k_image_resized:
  case event::k_render_area_changed:
    m_compile_flags |= k_metadata;
    break;
  case event::k_attachment_changed:
    m_compile_flags |= k_schedule;
    break;
  case event::k_descriptor_changed:
    m_compile_flags |= k_vk_descriptor;
    break;
  case event::k_external_image_layout_changed:
  case event::k_external_access_changed:
  case event::k_external_stage_changed:
  case event::k_external_sync_changed:
  case event::k_image_load_op_changed:
    m_compile_flags |= k_vk_command;
    break;
  case event::k_update_pipeline:
    vk_command::update_pipeline(
      static_cast<const interface::pass_base *>(p_object));
    break;
  }
}

void executor::compile(
  const interface::render_graph_base *p_render_graph, 
  const vkpp::ptr<vkpp::queue> &queue) 
{
  /* digraph {
      Collection -> Dependency;
      Dependency -> Metadata;
      Metadata -> Schedule;
      Metadata -> VkAllocation;
      VkAllocation -> VkCommand;
      Schedule -> VkCommand;
      VkAllocation -> VkDescriptor;
  } */
  if (m_compile_flags == 0)
    return;

  uint8_t exe_compile_flags = m_compile_flags;
  if (m_compile_flags & k_collection)
    exe_compile_flags |= k_dependency | k_metadata 
                       | k_schedule | k_vk_allocation 
                       | k_vk_command | k_vk_descriptor;
  
  if (m_compile_flags & k_dependency)
    exe_compile_flags |= k_metadata | k_schedule 
                       | k_vk_allocation | k_vk_command 
                       | k_vk_descriptor;

  if (m_compile_flags & k_metadata)
    exe_compile_flags |= k_schedule | k_vk_allocation 
                       | k_vk_command | k_vk_descriptor;

  if (m_compile_flags & k_schedule)
    exe_compile_flags |= k_vk_command;

  if (m_compile_flags & k_vk_allocation)
    exe_compile_flags |= k_vk_command | k_vk_descriptor;
  
  m_compile_flags = 0u;

  if (exe_compile_flags & k_collection)
    m_p_compile_info->col = collection::create(*p_render_graph);
  
  if (exe_compile_flags & k_dependency)
    m_p_compile_info->dep = dependency::create({
      .render_graph = *p_render_graph, 
      .col = m_p_compile_info->col
    });

  if (exe_compile_flags & k_metadata)
    m_p_compile_info->meta = metadata::create({
      .render_graph = *p_render_graph,
      .col = m_p_compile_info->col,
      .dep = m_p_compile_info->dep
    });
  
  if (exe_compile_flags & k_schedule)
    m_p_compile_info->timeline = schedule::create({
      .render_graph = *p_render_graph,
      .col = m_p_compile_info->col,
      .dep = m_p_compile_info->dep,
      .meta = m_p_compile_info->meta
    });

  if (exe_compile_flags & k_vk_allocation)
    m_p_compile_info->allocation = vk_allocation::create(
      queue->get_device_ptr(), {
        .render_graph = *p_render_graph,
        .col = m_p_compile_info->col,
        .dep = m_p_compile_info->dep,
        .meta = m_p_compile_info->meta
      }
    );

  if (exe_compile_flags & k_vk_descriptor)
    m_p_compile_info->descriptor = vk_descriptor::create(
      queue->get_device_ptr(), {
        .render_graph = *p_render_graph,
        .col = m_p_compile_info->col,
        .dep = m_p_compile_info->dep,
        .meta = m_p_compile_info->meta,
        .allocation = m_p_compile_info->allocation
      }
    );

  if (exe_compile_flags & k_vk_command)
    m_p_compile_info->command = vk_command::create(
      queue->get_device_ptr(), {
        .render_graph = *p_render_graph,
        .col = m_p_compile_info->col,
        .dep = m_p_compile_info->dep,
        .meta = m_p_compile_info->meta,
        .timeline = m_p_compile_info->timeline,
        .allocation = m_p_compile_info->allocation
      }
    );

  vk_runner::create({
    .render_graph = *p_render_graph,
    .col = m_p_compile_info->col,
    .dep = m_p_compile_info->dep,
    .meta = m_p_compile_info->meta,
    .timeline = m_p_compile_info->timeline,
    .allocation = m_p_compile_info->allocation,
    .command = m_p_compile_info->command,
    .descriptor = m_p_compile_info->descriptor
  });
}

void executor::cmd_execute(const interface::render_graph_base *p_render_graph,
                           const vkpp::ptr<vkpp::command_buffer> &command_buffer) 
{
  const auto &queue = command_buffer->get_command_pool_ptr()->get_queue_ptr();
  compile(p_render_graph, queue);
  p_render_graph->pre_execute();

  vk_runner::run(command_buffer, {
    .render_graph = *p_render_graph,
    .col = m_p_compile_info->col,
    .dep = m_p_compile_info->dep,
    .meta = m_p_compile_info->meta,
    .timeline = m_p_compile_info->timeline,
    .allocation = m_p_compile_info->allocation,
    .command = m_p_compile_info->command,
    .descriptor = m_p_compile_info->descriptor
  });
}

const vkpp::ptr<vkpp::image_view> &executor::get_vk_image_view(
  const interface::managed_image *p_managed_image) 
{
  return vk_allocation::get_vk_image_view(p_managed_image);
}

const vkpp::ptr<vkpp::image_view> &executor::get_vk_image_view(
  const interface::combined_image *p_combined_image) 
{
  return vk_allocation::get_vk_image_view(p_combined_image);
}

const interface::buffer_view_t &executor::get_buffer_view(
  const interface::managed_buffer *p_managed_buffer) 
{
  return vk_allocation::get_buffer_view(p_managed_buffer);
}

const interface::buffer_view_t &executor::get_buffer_view(
  const interface::combined_buffer *p_combined_buffer) 
{
  return vk_allocation::get_buffer_view(p_combined_buffer);
}

uint32_t executor::get_subpass(const interface::pass_base *p_pass) 
{ 
  return schedule::get_u32_subpass_id(p_pass); 
}

const vkpp::ptr<vkpp::render_pass> &executor::get_vk_render_pass(
  const interface::pass_base *p_pass) const 
{
  return m_p_compile_info->command.get_pass_commands()[schedule::get_group_id(p_pass)].vk_render_pass;
}

const vkpp::ptr<vkpp::descriptor_set_layout> &executor::get_vk_descriptor_set_layout(
  const interface::pass_base *p_pass) 
{
  return vk_descriptor::get_vk_descriptor_set_layout(p_pass);
}

const vkpp::ptr<vkpp::descriptor_set> &executor::get_vk_descriptor_set(
  const interface::pass_base *p_pass) 
{
  return vk_descriptor::get_vk_descriptor_set(p_pass);
}

const interface::image_base *executor::get_input_image(
  const interface::input_base *p_input) 
{
  assert(dependency::get_input_resource(p_input)->get_type() == interface::resource_type::k_image);
  return static_cast<const interface::image_base *>(
    dependency::get_input_resource(p_input)
  );
}

const interface::buffer_base *executor::get_input_buffer(
  const interface::input_base *p_input) 
{
  assert(dependency::get_input_resource(p_input)->get_type() == interface::resource_type::k_buffer);
  return static_cast<const interface::buffer_base *>(
    dependency::get_input_resource(p_input)
  );
}

void *executor::get_mapped_data(
  const interface::managed_buffer *p_managed_buffer) 
{
  return vk_allocation::get_mapped_data(p_managed_buffer);
}

void *executor::get_mapped_data(
  const interface::combined_buffer *p_combined_buffer) 
{
  return vk_allocation::get_mapped_data(p_combined_buffer);
}

const vkpp::ptr<vkpp::pipeline_base> &executor::get_vk_pipeline(
  const interface::pass_base *p_pass) 
{
  return vk_command::get_vk_pipeline(p_pass);
}

} // namespace vkpp_rg::executor