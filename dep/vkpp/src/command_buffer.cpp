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

#include "vkpp/command_buffer.hpp"
#include <algorithm>

namespace vkpp 
{

ptr<command_buffer> command_buffer::create(
  const ptr<command_pool> &command_pool, 
  VkCommandBufferLevel level) 
{
  auto ret = std::make_shared<command_buffer>();
  ret->m_command_pool_ptr       = command_pool;
  
  VkCommandBufferAllocateInfo alloc_info = {};
  alloc_info.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  alloc_info.commandPool        = command_pool->get_handle();
  alloc_info.level              = level;
  alloc_info.commandBufferCount = 1;
  if (vkAllocateCommandBuffers(
    command_pool->get_device_ptr()->get_handle(), 
    &alloc_info, &ret->m_command_buffer) != VK_SUCCESS)
    return nullptr;
  
  return ret;
}

std::vector<ptr<command_buffer>> command_buffer::create_multiple(
  const ptr<command_pool> &command_pool, 
  uint32_t count,
  VkCommandBufferLevel level) 
{
  VkCommandBufferAllocateInfo alloc_info = {};
  alloc_info.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  alloc_info.commandPool        = command_pool->get_handle();
  alloc_info.level              = level;
  alloc_info.commandBufferCount = count;

  std::vector<VkCommandBuffer> handles(count);
  if (vkAllocateCommandBuffers(
    command_pool->get_device_ptr()->get_handle(), 
    &alloc_info, handles.data()) != VK_SUCCESS)
    return {};

  std::vector<ptr<command_buffer>> ret(count);
  for (uint32_t i = 0; i < count; ++i) 
  {
    auto ptr = std::make_shared<command_buffer>();
    ptr->m_command_pool_ptr = command_pool;
    ptr->m_command_buffer = handles[i];
    ret[i] = ptr;
  }
  return ret;
}

command_buffer::~command_buffer() 
{
  if (m_command_buffer) 
  {
    vkFreeCommandBuffers(
      m_command_pool_ptr->get_queue_ptr()->get_device_ptr()->get_handle(),
      m_command_pool_ptr->get_handle(), 1, &m_command_buffer);
  }
}

VkResult command_buffer::submit(
  const semaphore_stage_group &wait_semaphores, 
  const semaphore_group &signal_semaphores,
  const ptr<fence> &fence) const 
{
  VkSubmitInfo info = {};
  info.sType                 = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  info.commandBufferCount    = 1;
  info.pCommandBuffers       = &m_command_buffer;
  if (wait_semaphores.get_count()) 
  {
    info.waitSemaphoreCount  = wait_semaphores.get_count();
    info.pWaitSemaphores     = wait_semaphores.get_semaphores_ptr();
    info.pWaitDstStageMask   = wait_semaphores.get_wait_stages_ptr();
  }
  if (signal_semaphores.get_count()) 
  {
    info.signalSemaphoreCount = signal_semaphores.get_count();
    info.pSignalSemaphores    = signal_semaphores.get_semaphores_ptr();
  }
  std::lock_guard<std::mutex> lock_guard{m_command_pool_ptr->get_queue_ptr()->get_mutex()};
  return vkQueueSubmit(
    m_command_pool_ptr->get_queue_ptr()->get_handle(), 1, &info,
    fence ? fence->get_handle() : VK_NULL_HANDLE);
}

VkResult command_buffer::submit(const ptr<fence> &fence) const 
{
  VkSubmitInfo info = {};
  info.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  info.commandBufferCount = 1;
  info.pCommandBuffers    = &m_command_buffer;
  std::lock_guard<std::mutex> lock_guard{m_command_pool_ptr->get_queue_ptr()->get_mutex()};
  return vkQueueSubmit(
    m_command_pool_ptr->get_queue_ptr()->get_handle(), 1, &info,
    fence ? fence->get_handle() : VK_NULL_HANDLE);
}

VkResult command_buffer::begin(VkCommandBufferUsageFlags usage) const 
{
  VkCommandBufferBeginInfo begin_info = {};
  begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin_info.flags = usage;
  return vkBeginCommandBuffer(m_command_buffer, &begin_info);
}

VkResult command_buffer::begin_secondary(VkCommandBufferUsageFlags usage) const 
{
  VkCommandBufferBeginInfo begin_info = {};
  begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin_info.flags = usage;
/*
  VkCommandBufferInheritanceInfo inheritance_info = {};
  inheritance_info.sType                = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
  inheritance_info.pNext                = nullptr;
  inheritance_info.renderPass           = VK_NULL_HANDLE;
  inheritance_info.subpass              = 0;
  inheritance_info.framebuffer          = VK_NULL_HANDLE;
  inheritance_info.occlusionQueryEnable = VK_FALSE;
  inheritance_info.queryFlags           = 0;
  inheritance_info.pipelineStatistics   = 0;

  begin_info.pInheritanceInfo = &inheritance_info;
  */
 	VkCommandBufferInheritanceInfo inheritance_info = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};
	begin_info.pInheritanceInfo = &inheritance_info;
  
  return vkBeginCommandBuffer(m_command_buffer, &begin_info);
}

VkResult command_buffer::end() const { return vkEndCommandBuffer(m_command_buffer); }

VkResult command_buffer::reset(VkCommandBufferResetFlags flags) const 
{
  return vkResetCommandBuffer(m_command_buffer, flags);
}

void command_buffer::cmd_execute_commands(const std::vector<ptr<command_buffer>> &command_buffers) const 
{
  std::vector<VkCommandBuffer> handles(command_buffers.size());
  for (uint32_t i = 0; i < handles.size(); ++i)
    handles[i] = command_buffers[i]->get_handle();
  vkCmdExecuteCommands(m_command_buffer, handles.size(), handles.data());
}

void command_buffer::cmd_execute_command(const ptr<command_buffer> &command_buffer) const 
{
  VkCommandBuffer handle = command_buffer->get_handle();
  vkCmdExecuteCommands(m_command_buffer, 1, &handle);
}

void command_buffer::cmd_begin_render_pass(
  const ptr<render_pass> &render_pass, 
  const ptr<framebuffer> &framebuffer,
  const std::vector<VkClearValue> &clear_values, 
  const VkOffset2D &offset,
  const VkExtent2D &extent, 
  VkSubpassContents subpass_contents) const 
{
  VkRenderPassBeginInfo render_begin_info = {};
  render_begin_info.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  render_begin_info.renderPass        = render_pass->get_handle();
  render_begin_info.framebuffer       = framebuffer->get_handle();
  render_begin_info.renderArea.offset = offset;
  render_begin_info.renderArea.extent = extent;
  render_begin_info.clearValueCount   = clear_values.size();
  render_begin_info.pClearValues      = clear_values.data();
  vkCmdBeginRenderPass(m_command_buffer, &render_begin_info, subpass_contents);
}

void command_buffer::cmd_begin_render_pass(
  const ptr<render_pass> &render_pass, 
  const ptr<framebuffer> &framebuffer,
  const std::vector<VkClearValue> &clear_values,
  VkSubpassContents subpass_contents) const 
{
  VkRenderPassBeginInfo render_begin_info = {};
  render_begin_info.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  render_begin_info.renderPass        = render_pass->get_handle();
  render_begin_info.framebuffer       = framebuffer->get_handle();
  render_begin_info.renderArea.offset = {0, 0};
  render_begin_info.renderArea.extent = framebuffer->get_extent();
  render_begin_info.clearValueCount   = clear_values.size();
  render_begin_info.pClearValues      = clear_values.data();
  vkCmdBeginRenderPass(m_command_buffer, &render_begin_info, subpass_contents);
}

void command_buffer::cmd_begin_render_pass(
  const ptr<render_pass> &render_pass, 
  const ptr<imageless_framebuffer> &framebuffer,
  const std::vector<ptr<image_view>> &attachments,
  const std::vector<VkClearValue> &clear_values,
  VkSubpassContents subpass_contents) const 
{
  std::vector<VkImageView> attachment_handles(attachments.size());
  for (size_t i = 0; i < attachments.size(); ++i)
    attachment_handles[i] = attachments[i]->get_handle();

  //VkRenderPassAttachmentBeginInfo attachment_begin_info = {};
  //attachment_begin_info.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_ATTACHMENT_BEGIN_INFO;
  //attachment_begin_info.pNext           = nullptr;
  //attachment_begin_info.attachmentCount = attachment_handles.size();
  //attachment_begin_info.pAttachments    = attachment_handles.data();
   
  VkRenderPassAttachmentBeginInfo attachment_begin_info = {VK_STRUCTURE_TYPE_RENDER_PASS_ATTACHMENT_BEGIN_INFO};
	attachment_begin_info.attachmentCount = attachment_handles.size();
	attachment_begin_info.pAttachments = attachment_handles.data();

  VkRenderPassBeginInfo render_begin_info = {};
  render_begin_info.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  render_begin_info.renderPass        = render_pass->get_handle();
  render_begin_info.framebuffer       = framebuffer->get_handle();
  render_begin_info.renderArea.offset = {0, 0};
  render_begin_info.renderArea.extent = framebuffer->get_extent();
  render_begin_info.clearValueCount   = clear_values.size();
  render_begin_info.pClearValues      = clear_values.data();
  render_begin_info.pNext             = &attachment_begin_info;

  vkCmdBeginRenderPass(m_command_buffer, &render_begin_info, subpass_contents);
}

void command_buffer::cmd_end_render_pass() const 
{ 
  vkCmdEndRenderPass(m_command_buffer); 
}

void command_buffer::cmd_bind_pipeline(const ptr<pipeline_base> &pipeline) const 
{
  vkCmdBindPipeline(
    m_command_buffer, 
    pipeline->get_bind_point(), 
    pipeline->get_handle());
}

void command_buffer::cmd_bind_descriptor_sets(
  const std::vector<ptr<descriptor_set>> &descriptor_sets, 
  uint32_t first_set,
  const ptr<pipeline_layout> &pipeline_layout,
  VkPipelineBindPoint pipeline_bind_point,
  const std::vector<uint32_t> &offsets) const 
{
  std::vector<VkDescriptorSet> handles(descriptor_sets.size());
  for (uint32_t i = 0; i < handles.size(); ++i)
    handles[i] = descriptor_sets[i]->get_handle();
  
  vkCmdBindDescriptorSets(
    m_command_buffer, 
    pipeline_bind_point, 
    pipeline_layout->get_handle(), 
    first_set,
    handles.size(), handles.data(), 
    offsets.size(), offsets.data());
}

void command_buffer::cmd_bind_descriptor_sets(
  const std::vector<ptr<descriptor_set>> &descriptor_sets,
  const ptr<pipeline_layout> &pipeline_layout,
  VkPipelineBindPoint pipeline_bind_point,
  const std::vector<uint32_t> &offsets) const 
{
  cmd_bind_descriptor_sets(
    descriptor_sets, 0, 
    pipeline_layout, 
    pipeline_bind_point, 
    offsets);
}

void command_buffer::cmd_bind_descriptor_sets(
  const std::vector<ptr<descriptor_set>> &descriptor_sets, 
  uint32_t first_set,
  const ptr<pipeline_base> &pipeline,
  const std::vector<uint32_t> &offsets) const 
{
  cmd_bind_descriptor_sets(
    descriptor_sets, 
    first_set, 
    pipeline->get_pipeline_layout_ptr(), 
    pipeline->get_bind_point(), offsets);
}

void command_buffer::cmd_bind_descriptor_sets(
  const std::vector<ptr<descriptor_set>> &descriptor_sets,
  const ptr<pipeline_base> &pipeline,
  const std::vector<uint32_t> &offsets) const 
{
  cmd_bind_descriptor_sets(
    descriptor_sets, 
    pipeline->get_pipeline_layout_ptr(), 
    pipeline->get_bind_point(), offsets);
}

void command_buffer::cmd_bind_vertex_buffer(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset, 
  uint32_t start_slot) const 
{
  VkBuffer handle = buffer->get_handle();
  vkCmdBindVertexBuffers(
    m_command_buffer, 
    start_slot, 
    1, 
    &handle, &offset);
}

void command_buffer::cmd_bind_vertex_buffers(
  const std::vector<ptr<buffer_base>>& buffers,
  const std::vector<VkDeviceSize>& offsets,
  uint32_t start_slot) const
{
  assert(buffers.size() == offsets.size());

  std::vector<VkBuffer> handles;
  for (const auto& buffer : buffers)
    handles.push_back(buffer->get_handle());

  vkCmdBindVertexBuffers(
    m_command_buffer,
    start_slot,
    static_cast<uint32_t>(handles.size()),
    handles.data(),
    offsets.data());
}


void command_buffer::cmd_copy(
  const ptr<buffer_base> &src, 
  const ptr<buffer_base> &dst,
  const std::vector<VkBufferCopy> &regions) const 
{
  vkCmdCopyBuffer(
    m_command_buffer, 
    src->get_handle(), 
    dst->get_handle(), 
    regions.size(), regions.data());
}

void command_buffer::cmd_copy(
  const ptr<buffer_base> &src, 
  const ptr<image_base> &dst,
  const std::vector<VkBufferImageCopy> &regions, 
  VkImageLayout layout) const 
{
  vkCmdCopyBufferToImage(
    m_command_buffer, 
    src->get_handle(), 
    dst->get_handle(), 
    layout, regions.size(),
    regions.data());
}

void command_buffer::cmd_copy(
  const ptr<image_base> &src, 
  const ptr<buffer_base> &dst,
  const std::vector<VkBufferImageCopy> &regions, 
  VkImageLayout layout) const 
{
  vkCmdCopyImageToBuffer(
    m_command_buffer, 
    src->get_handle(), 
    layout, 
    dst->get_handle(), 
    regions.size(),
    regions.data());
}

void command_buffer::cmd_copy(
  const ptr<image_base> &src, 
  const ptr<image_base> &dst,
  const std::vector<VkImageCopy> &regions, 
  VkImageLayout src_layout,
  VkImageLayout dst_layout) const 
{
  vkCmdCopyImage(
    m_command_buffer, 
    src->get_handle(), 
    src_layout, 
    dst->get_handle(), 
    dst_layout, 
    regions.size(),
    regions.data());
}

void command_buffer::cmd_draw(
  uint32_t vertex_count, 
  uint32_t instance_count, 
  uint32_t first_vertex,
  uint32_t first_instance) const 
{
  vkCmdDraw(
    m_command_buffer, 
    vertex_count, 
    instance_count, 
    first_vertex, 
    first_instance);
}

void command_buffer::cmd_draw_indirect(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset, 
  uint32_t draw_count,
  uint32_t stride) const 
{
  vkCmdDrawIndirect(
    m_command_buffer, 
    buffer->get_handle(), 
    offset, draw_count, stride);
}

void command_buffer::cmd_draw_indirect_count(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset,
  const ptr<buffer_base> &count_buffer, 
  VkDeviceSize count_buffer_offset,
  uint32_t max_draw_count, 
  uint32_t stride) const 
{
  vkCmdDrawIndirectCount(
    m_command_buffer, 
    buffer->get_handle(), 
    offset, 
    count_buffer->get_handle(),
    count_buffer_offset, 
    max_draw_count, stride);
}

void command_buffer::cmd_draw_indexed(
  uint32_t index_count, 
  uint32_t instance_count, 
  uint32_t first_index,
  int32_t vertex_offset, 
  uint32_t first_instance) const 
{
  vkCmdDrawIndexed(
    m_command_buffer, 
    index_count, 
    instance_count, 
    first_index, 
    vertex_offset, 
    first_instance);
}

void command_buffer::cmd_draw_indexed_indirect(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset, 
  uint32_t draw_count,
  uint32_t stride) const 
{
  vkCmdDrawIndexedIndirect(
    m_command_buffer, 
    buffer->get_handle(), 
    offset, draw_count, stride);
}

void command_buffer::cmd_draw_indexed_indirect_count(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset,
  const ptr<buffer_base> &count_buffer, 
  VkDeviceSize count_buffer_offset,
  uint32_t max_draw_count, 
  uint32_t stride) const 
{
  vkCmdDrawIndexedIndirectCount(
    m_command_buffer, 
    buffer->get_handle(), 
    offset, 
    count_buffer->get_handle(),
    count_buffer_offset, 
    max_draw_count, stride);
}

void command_buffer::cmd_next_subpass(VkSubpassContents subpass_contents) const 
{
  vkCmdNextSubpass(m_command_buffer, subpass_contents);
}

void command_buffer::cmd_pipeline_barrier(
  VkPipelineStageFlags src_stage, 
  VkPipelineStageFlags dst_stage,
  const std::vector<VkMemoryBarrier> &memory_barriers,
  const std::vector<VkBufferMemoryBarrier> &buffer_memory_barriers,
  const std::vector<VkImageMemoryBarrier> &image_memory_barriers) const 
{
  vkCmdPipelineBarrier(
    m_command_buffer, 
    src_stage, dst_stage, 0, 
    memory_barriers.size(), memory_barriers.data(),
    buffer_memory_barriers.size(), buffer_memory_barriers.data(), 
    image_memory_barriers.size(), image_memory_barriers.data());
}

void command_buffer::cmd_bind_index_buffer(
  const ptr<buffer_base> &buffer, 
  VkDeviceSize offset, 
  VkIndexType type) const 
{
  vkCmdBindIndexBuffer(
    m_command_buffer, 
    buffer->get_handle(), 
    offset, type);
}

void command_buffer::cmd_set_viewport(const std::vector<VkViewport> &viewports) const 
{
  vkCmdSetViewport(
    m_command_buffer, 0, 
    viewports.size(), viewports.data());
}

void command_buffer::cmd_set_scissor(const std::vector<VkRect2D> &scissors) const 
{
  vkCmdSetScissor(
    m_command_buffer, 0, 
    scissors.size(), scissors.data());
}

void command_buffer::cmd_push_constants(
  const ptr<pipeline_layout> &pipeline_layout, 
  VkShaderStageFlags shader_stage,
  uint32_t offset, 
  uint32_t size, 
  const void *data) const 
{
  vkCmdPushConstants(
    m_command_buffer, 
    pipeline_layout->get_handle(), 
    shader_stage, offset, size, data);
}

void command_buffer::cmd_blit_image(
  const ptr<image_base> &src, 
  const ptr<image_base> &dst, 
  const VkImageBlit &blit,
  VkFilter filter) const 
{
  vkCmdBlitImage(
    m_command_buffer, 
    src->get_handle(), 
    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 
    dst->get_handle(),
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
    1, 
    &blit, 
    filter);
}

void command_buffer::cmd_blit_image(
  const ptr<image_view> &src_view, 
  const ptr<image_view> &dst_view,
  VkFilter filter) const 
{
  std::vector<VkImageBlit> blits;
  const auto &src_subres = src_view->get_subresource_range(), dst_subres = dst_view->get_subresource_range();
  const auto &src_extent = src_view->get_image_ptr()->get_extent(), dst_extent = dst_view->get_image_ptr()->get_extent();
  for (uint32_t i = src_subres.baseMipLevel; i < src_subres.baseMipLevel + src_subres.levelCount; ++i) 
  {
    VkImageBlit blit = {};
    blit.srcSubresource = {src_subres.aspectMask, i, src_subres.baseArrayLayer, src_subres.layerCount};
    blit.dstSubresource = {dst_subres.aspectMask, i, dst_subres.baseArrayLayer, dst_subres.layerCount};
    blit.srcOffsets[1] = {
        (int32_t)std::max(1u, src_extent.width >> i),
        (int32_t)std::max(1u, src_extent.height >> i),
        (int32_t)std::max(1u, src_extent.depth >> i),
    };
    blit.dstOffsets[1] = {
        (int32_t)std::max(1u, dst_extent.width >> i),
        (int32_t)std::max(1u, dst_extent.height >> i),
        (int32_t)std::max(1u, dst_extent.depth >> i),
    };
    blits.push_back(blit);
  }
  vkCmdBlitImage(
    m_command_buffer, 
    src_view->get_image_ptr()->get_handle(), 
    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    dst_view->get_image_ptr()->get_handle(), 
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
    blits.size(),
    blits.data(), 
    filter);
}

void command_buffer::cmd_generate_mipmap_2d(
  const ptr<image_base> &image, 
  VkPipelineStageFlagBits src_stage,
  VkPipelineStageFlagBits dst_stage, 
  VkAccessFlags src_access_mask,
  VkAccessFlags dst_access_mask, 
  VkImageLayout old_layout,
  VkImageLayout new_layout) const 
{
  if (image->get_mip_levels() == 1) 
  {
    VkImageSubresourceLayers subresource = {};
    subresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    subresource.mipLevel       = 0;
    subresource.baseArrayLayer = 0;
    subresource.layerCount     = image->get_array_layers();
    cmd_pipeline_barrier(
      src_stage, dst_stage, {}, {}, 
      image->get_memory_barriers({subresource}, 
      src_access_mask, 
      dst_access_mask, 
      old_layout, 
      new_layout));
    return;
  }
  auto mip_width = (int32_t)image->get_extent().width, mip_height = (int32_t)image->get_extent().height;
  for (uint32_t i = 1; i < image->get_mip_levels(); ++i) 
  {
    VkImageBlit blit = {};
    blit.srcOffsets[0]                 = {0, 0, 0};
    blit.srcOffsets[1]                 = {mip_width, mip_height, (int32_t)image->get_extent().depth};
    blit.srcSubresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.mipLevel       = i - 1;
    blit.srcSubresource.baseArrayLayer = 0;
    blit.srcSubresource.layerCount     = image->get_array_layers();
    mip_width                          = std::max(mip_width / 2, 1);
    mip_height                         = std::max(mip_height / 2, 1);
    blit.dstOffsets[0]                 = {0, 0, 0};
    blit.dstOffsets[1]                 = {mip_width, mip_height, (int32_t)image->get_extent().depth};
    blit.dstSubresource.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    blit.dstSubresource.mipLevel       = i;
    blit.dstSubresource.baseArrayLayer = 0;
    blit.dstSubresource.layerCount     = image->get_array_layers();

    cmd_pipeline_barrier(
      i == 1 ? src_stage : VK_PIPELINE_STAGE_TRANSFER_BIT, 
      VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {},
		  image->get_memory_barriers(
		    {blit.srcSubresource}, 
        i == 1 ? src_access_mask : VK_ACCESS_TRANSFER_WRITE_BIT,
		    VK_ACCESS_TRANSFER_READ_BIT, 
        i == 1 ? old_layout : VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL));
		
    cmd_pipeline_barrier(
      i == 1 ? src_stage : VK_PIPELINE_STAGE_TRANSFER_BIT, 
      VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {},
		  image->get_memory_barriers(
        {blit.dstSubresource}, 
        i == 1 ? src_access_mask : 0,
		    VK_ACCESS_TRANSFER_WRITE_BIT, 
        VK_IMAGE_LAYOUT_UNDEFINED,
		    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL));
    
    cmd_blit_image(image, image, blit, VK_FILTER_LINEAR);

		cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TRANSFER_BIT, dst_stage, {}, {},
		  image->get_memory_barriers(
        {blit.srcSubresource}, 
        0, 
        dst_access_mask,
		    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 
        new_layout));

		if (i == image->get_mip_levels() - 1) {
			cmd_pipeline_barrier(
        VK_PIPELINE_STAGE_TRANSFER_BIT, 
        dst_stage, {}, {},
			  image->get_memory_barriers(
          {blit.dstSubresource}, 
          VK_ACCESS_TRANSFER_WRITE_BIT,
			    dst_access_mask, 
          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			    new_layout));
    }
  }
}

void command_buffer::cmd_clear_color_image(
  const ptr<image_base> &image, 
  VkImageLayout layout,
  const VkClearColorValue &color,
  const std::vector<VkImageSubresourceRange> &regions) const 
{
  vkCmdClearColorImage(
    m_command_buffer, 
    image->get_handle(), 
    layout, 
    &color, 
    regions.size(), 
    regions.data());
}

void command_buffer::cmd_clear_color_image(
  const ptr<image_base> &image, 
  VkImageLayout layout,
  const VkClearColorValue &color) const 
{
  cmd_clear_color_image(image, layout, color, {image->get_subresource_range(VK_IMAGE_ASPECT_COLOR_BIT)});
}

void command_buffer::cmd_dispatch(uint32_t group_x, uint32_t group_y, uint32_t group_z) const 
{
  vkCmdDispatch(m_command_buffer, group_x, group_y, group_z);
}

void command_buffer::cmd_dispatch_indirect(const ptr<buffer_base> &buffer, VkDeviceSize offset) const
{
  vkCmdDispatchIndirect(m_command_buffer, buffer->get_handle(), offset);
}

void command_buffer::cmd_reset_query_pool(
  const ptr<query_pool> &query_pool, 
  uint32_t first_query,
  uint32_t query_count) const 
{
  vkCmdResetQueryPool(m_command_buffer, query_pool->get_handle(), first_query, query_count);
}

void command_buffer::cmd_reset_query_pool(const ptr<query_pool> &query_pool) const 
{
  vkCmdResetQueryPool(m_command_buffer, query_pool->get_handle(), 0, query_pool->get_count());
}

void command_buffer::cmd_write_timestamp(
  VkPipelineStageFlagBits stage, 
  const ptr<query_pool> &query_pool,
  uint32_t query) const 
{
  vkCmdWriteTimestamp(m_command_buffer, stage, query_pool->get_handle(), query);
}

} // namespace vkpp