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

#ifdef VKPP_ENABLE_IMGUI
#ifndef VKPP_IMGUI_HELPER_HPP
#define VKPP_IMGUI_HELPER_HPP

#include <imgui.h>
#include <imgui_impl_glfw.h>

#include "buffer.hpp"
#include "command_buffer.hpp"
#include "command_pool.hpp"
#include "image.hpp"
#include "image_view.hpp"
#include "sampler.hpp"

namespace vkpp {

struct imgui_info_t 
{
  ptr<image> font_texture;
  ptr<image_view> font_texture_view;
  ptr<sampler> font_texture_sampler;
};

extern imgui_info_t k_imgui_info;

template <typename FontLoaderFunc>
inline void imgui_init(GLFWwindow *window, const ptr<command_pool> &command_pool, FontLoaderFunc &&font_loader_func) 
{
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui_ImplGlfw_InitForVulkan(window, true);

  font_loader_func();

  unsigned char *data;
  int width, height;
  ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&data, &width, &height);
  uint32_t data_size = width * height * 4;

  k_imgui_info.font_texture = image::create_texture_2d(
    command_pool->get_device_ptr(), 
    {(uint32_t)width, (uint32_t)height}, 1,
    VK_FORMAT_R8G8B8A8_UNORM, 
    VK_IMAGE_USAGE_SAMPLED_BIT | 
    VK_IMAGE_USAGE_TRANSFER_DST_BIT
  );
  
  ImGui::GetIO().Fonts->SetTexID((ImTextureID)(intptr_t)k_imgui_info.font_texture->get_handle());

  {
    ptr<fence> fence = fence::create(command_pool->get_device_ptr());
    ptr<buffer> staging_buffer = buffer::create_staging(
      command_pool->get_device_ptr(), data, data + data_size);

    ptr<command_buffer> command_buffer = command_buffer::create(command_pool);
    command_buffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

    VkBufferImageCopy region = {};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = {0, 0, 0};
    region.imageExtent = {(uint32_t)width, (uint32_t)height, 1};

    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {},
      k_imgui_info.font_texture->get_dst_memory_barriers(
      {region}, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
    );

    command_buffer->cmd_copy(staging_buffer, k_imgui_info.font_texture, {region});
    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TRANSFER_BIT, 
      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, {}, {},
      k_imgui_info.font_texture->get_dst_memory_barriers(
        {region}, VK_ACCESS_TRANSFER_WRITE_BIT, 
        VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));

    command_buffer->end();

    command_buffer->submit(fence);
    fence->wait();
  }

  k_imgui_info.font_texture_view = image_view::create(
    k_imgui_info.font_texture, VK_IMAGE_VIEW_TYPE_2D,
    k_imgui_info.font_texture->get_format(), VK_IMAGE_ASPECT_COLOR_BIT);
  
  k_imgui_info.font_texture_sampler = sampler::create(
    command_pool->get_device_ptr(), 
    VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_REPEAT);
}

inline void imgui_init(GLFWwindow *window, const ptr<command_pool> &command_pool) 
{
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui_ImplGlfw_InitForVulkan(window, true);

  unsigned char *data;
  int width, height;
  ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&data, &width, &height);
  uint32_t data_size = width * height * 4;

  k_imgui_info.font_texture = image::create_texture_2d(
    command_pool->get_device_ptr(), 
    {(uint32_t)width, (uint32_t)height}, 1,
    VK_FORMAT_R8G8B8A8_UNORM, 
    VK_IMAGE_USAGE_SAMPLED_BIT | 
    VK_IMAGE_USAGE_TRANSFER_DST_BIT
  );
  
  ImGui::GetIO().Fonts->SetTexID((ImTextureID)(intptr_t)k_imgui_info.font_texture->get_handle());

  {
    ptr<fence> fence = fence::create(command_pool->get_device_ptr());
    ptr<buffer> staging_buffer = buffer::create_staging(
      command_pool->get_device_ptr(), data, data + data_size);

    ptr<command_buffer> command_buffer = command_buffer::create(command_pool);
    command_buffer->begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

    VkBufferImageCopy region = {};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = {0, 0, 0};
    region.imageExtent = {(uint32_t)width, (uint32_t)height, 1};

    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {},
      k_imgui_info.font_texture->get_dst_memory_barriers(
      {region}, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
    );

    command_buffer->cmd_copy(staging_buffer, k_imgui_info.font_texture, {region});
    command_buffer->cmd_pipeline_barrier(
      VK_PIPELINE_STAGE_TRANSFER_BIT, 
      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, {}, {},
      k_imgui_info.font_texture->get_dst_memory_barriers(
        {region}, VK_ACCESS_TRANSFER_WRITE_BIT, 
        VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));

    command_buffer->end();

    command_buffer->submit(fence);
    fence->wait();
  }

  k_imgui_info.font_texture_view = image_view::create(
    k_imgui_info.font_texture, VK_IMAGE_VIEW_TYPE_2D,
    k_imgui_info.font_texture->get_format(), VK_IMAGE_ASPECT_COLOR_BIT);
  
  k_imgui_info.font_texture_sampler = sampler::create(
    command_pool->get_device_ptr(), 
    VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_REPEAT);
}

inline void imgui_new_frame() 
{
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

inline void imgui_release()
{
  k_imgui_info.font_texture.reset();
  k_imgui_info.font_texture_view.reset();
  k_imgui_info.font_texture_sampler.reset();
}

} // namespace vkpp

#endif // VKPP_IMGUI_HELPER_HPP

#endif // VKPP_ENABLE_IMGUI
