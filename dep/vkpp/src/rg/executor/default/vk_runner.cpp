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

#include "vk_runner.hpp"

#include "../barrier.hpp"

namespace vkpp_rg_executor 
{

vk_runner vk_runner::create(const vk_runner::args_t &args) 
{
  args.col.clear_info(&resource_info_t::vk_runner);
  return {};
}

void vk_runner::cmd_pipeline_barriers(
  const vkpp::ptr<vkpp::command_buffer> &command_buffer,
  std::span<const barrier_cmd_t> barrier_cmds) 
{
  if (barrier_cmds.empty())
    return;

  std::vector<VkBufferMemoryBarrier2> buffer_barriers;
  std::vector<VkImageMemoryBarrier2> image_barriers;

  for (const auto &cmd : barrier_cmds) 
  {
    cmd.p_resource->visit(overloaded_t(
      [&](const image_resource auto *p_image) 
      {
        const auto &vk_view = p_image->get_vk_image_view();
        image_barriers.push_back({
          .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
          .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
          .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
          .image = vk_view->get_image_ptr()->get_handle(),
          .subresourceRange = vk_view->get_subresource_range()
        });
          
        copy_vk_barrier(cmd, &image_barriers.back());
      },
      [&](const buffer_resource auto *p_buffer) 
      {
        const auto &view = p_buffer->get_buffer_view();
        buffer_barriers.push_back({
          .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
          .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
          .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
          .buffer = view.buffer->get_handle(),
          .offset = view.offset,
          .size = view.size
        });
        copy_vk_barrier(cmd, &buffer_barriers.back());
      })
    );
  }

  VkDependencyInfo dep_info = {
    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .bufferMemoryBarrierCount = (uint32_t)buffer_barriers.size(),
    .pBufferMemoryBarriers = buffer_barriers.data(),
    .imageMemoryBarrierCount = (uint32_t)image_barriers.size(),
    .pImageMemoryBarriers = image_barriers.data()
  };
  
  vkCmdPipelineBarrier2(command_buffer->get_handle(), &dep_info);
}

void vk_runner::update_ext_cache(const vk_runner::args_t &args) 
{
  for (const resource_base *p_ext_resource : args.meta.get_ext_resources()) 
  {
    auto &cache = get_runner_cache(p_ext_resource);
    p_ext_resource->visit(overloaded_t(
      [&](const external_image_base *p_ext_image) 
      {
        const auto &image_view = p_ext_image->get_vk_image_view();
        cache.ext_changed = image_view != cache.ext_image_view_cache;
        cache.ext_image_view_cache = image_view;
      },
      [&](const external_buffer_base *p_ext_buffer) 
      {
        const auto &buffer_view = p_ext_buffer->get_buffer_view();
        cache.ext_changed = buffer_view != cache.ext_buffer_view_cache;
        cache.ext_buffer_view_cache = buffer_view;
      },
      [](auto &&) {}));
  }
}

void vk_runner::run(const vkpp::ptr<vkpp::command_buffer> &command_buffer, 
                    const args_t &args) 
{
  update_ext_cache(args);
  args.descriptor.vk_update_external(args.dep.get_passes());

  const auto run_pass = [&](const pass_base *p_pass) 
  {
    vk_command::create_pipeline(p_pass);
    p_pass->cmd_execute(command_buffer);
  };

  for (const auto &pass_cmd : args.command.get_pass_commands()) 
  {
    cmd_pipeline_barriers(command_buffer, pass_cmd.prior_barriers);

    if (pass_cmd.vk_render_pass) 
    {
      const auto &attachments = pass_cmd.attachments;
      // Fetch Attachment Clear Values and Attachment Image Views
      std::vector<VkClearValue> clear_values;
      std::vector<VkImageView> attachment_vk_views;
      if (pass_cmd.has_clear_values)
        clear_values.reserve(attachments.size());
      
      attachment_vk_views.reserve(attachments.size());

      for (const auto &att : attachments) 
      {
        if (pass_cmd.has_clear_values)
          att->visit(overloaded_t(
            [&](const attachment_image auto *p_att_image) 
            {
              clear_values.push_back(p_att_image->get_clear_value());
            },
            [&](const auto *p_image) 
            { 
              clear_values.push_back({}); 
            })
          );
        
        attachment_vk_views.push_back(att->get_vk_image_view()->get_handle());
      }

      VkRenderPassAttachmentBeginInfo attachment_begin_info = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_ATTACHMENT_BEGIN_INFO,
        .attachmentCount = (uint32_t)attachment_vk_views.size(),
        .pAttachments = attachment_vk_views.data()
      };

      VkRenderPassBeginInfo render_begin_info = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
      render_begin_info.renderPass = pass_cmd.vk_render_pass->get_handle();
      render_begin_info.framebuffer = pass_cmd.vk_framebuffer->get_handle();
      render_begin_info.renderArea.offset = {0u, 0u};
      render_begin_info.renderArea.extent = metadata::get_pass_render_area(pass_cmd.subpasses[0]).extent;
      render_begin_info.clearValueCount = clear_values.size();
      render_begin_info.pClearValues = clear_values.data();
      render_begin_info.pNext = &attachment_begin_info;

      vkCmdBeginRenderPass(
        command_buffer->get_handle(), 
        &render_begin_info, 
        VK_SUBPASS_CONTENTS_INLINE
      );

      run_pass(pass_cmd.subpasses.front());
      for (std::size_t i = 1; i < pass_cmd.subpasses.size(); ++i) 
      {
        vkCmdNextSubpass(command_buffer->get_handle(), VK_SUBPASS_CONTENTS_INLINE);
        run_pass(pass_cmd.subpasses[i]);
      }

      vkCmdEndRenderPass(command_buffer->get_handle());
    } 
    else 
    {
      assert(pass_cmd.subpasses.size() == 1);
      run_pass(pass_cmd.subpasses.front());
    }
  }

  cmd_pipeline_barriers(command_buffer, args.command.get_post_barriers());
}

} // namespace vkpp_rg_executor