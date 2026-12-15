//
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

#ifndef VKPP_COMMAND_BUFFER_HPP
#define VKPP_COMMAND_BUFFER_HPP

#include "buffer_base.hpp"
#include "command_pool.hpp"
#include "descriptor_set.hpp"
#include "device_object_base.hpp"
#include "fence.hpp"
#include "framebuffer.hpp"
#include "imageless_framebuffer.hpp"
#include "pipeline_base.hpp"
#include "query_pool.hpp"
#include "render_pass.hpp"
#include "semaphore.hpp"

#include "volk.h"
#include <map>
#include <memory>
#include <vector>

namespace vkpp 
{
  
class command_buffer : public device_object_base 
{
private:
  ptr<command_pool> m_command_pool_ptr;
  VkCommandBuffer m_command_buffer{VK_NULL_HANDLE};

public:
  static ptr<command_buffer> create(
    const ptr<command_pool> &command_pool, 
    VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY
  );

  static std::vector<ptr<command_buffer>> create_multiple(
    const ptr<command_pool> &command_pool, 
    uint32_t count, 
    VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY
  );

  VkResult submit(
    const semaphore_stage_group &wait_semaphores = semaphore_stage_group(),
    const semaphore_group &signal_semaphores = semaphore_group(),
    const ptr<fence> &fence = nullptr) const;
  
  VkResult submit(const ptr<fence> &fence = nullptr) const;

  VkResult reset(VkCommandBufferResetFlags flags = 0) const;

  VkResult begin(VkCommandBufferUsageFlags usage = 0) const;
  
  VkResult begin_secondary(VkCommandBufferUsageFlags usage = 0) const;

  VkResult end() const;

  void cmd_execute_commands(const std::vector<ptr<command_buffer>> &command_buffers) const;
  
  void cmd_execute_command(const ptr<command_buffer> &command_buffer) const;

  void cmd_begin_render_pass(
    const ptr<render_pass> &render_pass,
    const ptr<framebuffer> &framebuffer,
    const std::vector<VkClearValue> &clear_values, 
    const VkOffset2D &offset,
    const VkExtent2D &extent,
    VkSubpassContents subpass_contents = VK_SUBPASS_CONTENTS_INLINE) const;

  void cmd_begin_render_pass(
    const ptr<render_pass> &render_pass, 
    const ptr<framebuffer> &framebuffer,
    const std::vector<VkClearValue> &clear_values,
    VkSubpassContents subpass_contents = VK_SUBPASS_CONTENTS_INLINE) const;

  void cmd_begin_render_pass(
    const ptr<render_pass> &render_pass, 
    const ptr<imageless_framebuffer> &framebuffer,
    const std::vector<ptr<image_view>> &attachments,
    const std::vector<VkClearValue> &clear_values,
    VkSubpassContents subpass_contents = VK_SUBPASS_CONTENTS_INLINE) const;

  void cmd_end_render_pass() const;

  void cmd_bind_pipeline(const ptr<pipeline_base> &pipeline) const;

  void cmd_bind_descriptor_sets(
    const std::vector<ptr<descriptor_set>> &descriptor_sets, 
    uint32_t first_set,
    const ptr<pipeline_layout> &pipeline_layout, 
    VkPipelineBindPoint pipeline_bind_point,
    const std::vector<uint32_t> &offsets = {}) const;
  
  void cmd_bind_descriptor_sets(
    const std::vector<ptr<descriptor_set>> &descriptor_sets,
    const ptr<pipeline_layout> &pipeline_layout, 
    VkPipelineBindPoint pipeline_bind_point,
    const std::vector<uint32_t> &offsets = {}) const;
  
  void cmd_bind_descriptor_sets(
    const std::vector<ptr<descriptor_set>> &descriptor_sets,
    const ptr<pipeline_base> &pipeline, 
    const std::vector<uint32_t> &offsets = {}) const;
  
  void cmd_bind_descriptor_sets(
    const std::vector<ptr<descriptor_set>> &descriptor_sets, 
    uint32_t first_set,
    const ptr<pipeline_base> &pipeline, 
    const std::vector<uint32_t> &offsets = {}) const;

  void cmd_bind_vertex_buffer(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset, 
    uint32_t start_slot = 0) const;

  void cmd_bind_vertex_buffers(
    const std::vector<vkpp::ptr<buffer_base>>& buffers,
    const std::vector<VkDeviceSize>& offsets,
    uint32_t start_slot = 0) const;

  void cmd_bind_index_buffer(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset, 
    VkIndexType type) const;

  void cmd_set_viewport(const std::vector<VkViewport> &viewports) const;

  void cmd_set_scissor(const std::vector<VkRect2D> &scissors) const;

  void cmd_push_constants(
    const ptr<pipeline_layout> &pipeline_layout, 
    VkShaderStageFlags shader_stage, 
    uint32_t offset,
    uint32_t size, 
    const void *data) const;

  void cmd_copy(
    const ptr<buffer_base> &src, 
    const ptr<buffer_base> &dst,
    const std::vector<VkBufferCopy> &regions) const;

  void cmd_copy(
    const ptr<buffer_base> &src, 
    const ptr<image_base> &dst, 
    const std::vector<VkBufferImageCopy> &regions,
    VkImageLayout dst_layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) const;

  void cmd_copy(
    const ptr<image_base> &src, 
    const ptr<buffer_base> &dst, 
    const std::vector<VkBufferImageCopy> &regions,
    VkImageLayout src_layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) const;

  void cmd_copy(
    const ptr<image_base> &src, 
    const ptr<image_base> &dst, 
    const std::vector<VkImageCopy> &regions,
    VkImageLayout src_layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    VkImageLayout dst_layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) const;

  void cmd_draw(
    uint32_t vertex_count, 
    uint32_t instance_count, 
    uint32_t first_vertex, 
    uint32_t first_instance) const;

  void cmd_draw_indirect(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset, 
    uint32_t draw_count,
    uint32_t stride = sizeof(VkDrawIndirectCommand)) const;

  void cmd_draw_indirect_count(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset, 
    const ptr<buffer_base> &count_buffer,
    VkDeviceSize count_buffer_offset, 
    uint32_t max_draw_count,
    uint32_t stride = sizeof(VkDrawIndirectCommand)) const;

  void cmd_draw_indexed(
    uint32_t index_count, 
    uint32_t instance_count, 
    uint32_t first_index, 
    int32_t vertex_offset,
    uint32_t first_instance) const;

  void cmd_draw_indexed_indirect(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset, 
    uint32_t draw_count,
    uint32_t stride = sizeof(VkDrawIndexedIndirectCommand)) const;

  void cmd_draw_indexed_indirect_count(
    const ptr<buffer_base> &buffer, 
    VkDeviceSize offset,
    const ptr<buffer_base> &count_buffer, 
    VkDeviceSize count_buffer_offset,
    uint32_t max_draw_count,
    uint32_t stride = sizeof(VkDrawIndexedIndirectCommand)) const;

  void cmd_next_subpass(VkSubpassContents subpass_contents = VK_SUBPASS_CONTENTS_INLINE) const;

  void cmd_pipeline_barrier(
    VkPipelineStageFlags src_stage, 
    VkPipelineStageFlags dst_stage,
    const std::vector<VkMemoryBarrier> &memory_barriers,
    const std::vector<VkBufferMemoryBarrier> &buffer_memory_barriers,
    const std::vector<VkImageMemoryBarrier> &image_memory_barriers) const;

  void cmd_blit_image(
    const ptr<image_base> &src, 
    const ptr<image_base> &dst, 
    const VkImageBlit &blit,
    VkFilter filter) const;

  void cmd_blit_image(
    const ptr<vkpp::image_view> &src_view, 
    const ptr<vkpp::image_view> &dst_view,
    VkFilter filter) const;

  void cmd_clear_color_image(
    const ptr<image_base> &image, 
    VkImageLayout layout, 
    const VkClearColorValue &color,
    const std::vector<VkImageSubresourceRange> &regions) const;

  void cmd_clear_color_image(
    const ptr<image_base> &image, 
    VkImageLayout layout,
    const VkClearColorValue &color = {}) const;

  void cmd_generate_mipmap_2d(
    const ptr<image_base> &image, 
    VkPipelineStageFlagBits src_stage,
    VkPipelineStageFlagBits dst_stage, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask, 
    VkImageLayout old_layout, 
    VkImageLayout new_layout) const;

  void cmd_dispatch(uint32_t group_x, uint32_t group_y, uint32_t group_z) const;

  void cmd_dispatch_indirect(const ptr<buffer_base> &buffer, VkDeviceSize offset = 0) const;

  void cmd_reset_query_pool(const ptr<query_pool> &query_pool, uint32_t first_query, uint32_t query_count) const;

  void cmd_reset_query_pool(const ptr<query_pool> &query_pool) const;

  void cmd_write_timestamp(VkPipelineStageFlagBits stage, const ptr<query_pool> &query_pool, uint32_t query) const;

  VkCommandBuffer get_handle() const { return m_command_buffer; }

  const ptr<command_pool> &get_command_pool_ptr() const { return m_command_pool_ptr; }
  
  const ptr<device> &get_device_ptr() const override { return m_command_pool_ptr->get_device_ptr(); };
  
  ~command_buffer() override;
};

} // namespace vkpp

#endif // VKPP_COMMAND_BUFFER_HPP
