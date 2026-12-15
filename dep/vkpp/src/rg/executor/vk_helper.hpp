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

#ifndef VKPP_RG_VK_HELPER_HPP
#define VKPP_RG_VK_HELPER_HPP

#include <volk.h>

inline static void update_vk_image_type_from_vk_image_view_type(
  VkImageType *p_image_type, VkImageViewType view_type) 
{
  // https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageViewCreateInfo.html
  switch (view_type) 
  {
  case VK_IMAGE_VIEW_TYPE_1D:
  case VK_IMAGE_VIEW_TYPE_1D_ARRAY:
    *p_image_type = VK_IMAGE_TYPE_1D;
    return;
  case VK_IMAGE_VIEW_TYPE_CUBE:
  case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY:
    *p_image_type = VK_IMAGE_TYPE_2D;
    return;
  case VK_IMAGE_VIEW_TYPE_2D:
  case VK_IMAGE_VIEW_TYPE_2D_ARRAY:
    if (*p_image_type == VK_IMAGE_TYPE_1D)
      *p_image_type = VK_IMAGE_TYPE_2D;
    return;
  case VK_IMAGE_VIEW_TYPE_3D:
    *p_image_type = VK_IMAGE_TYPE_3D;
    return;
  default:
    return;
  }
}

inline static constexpr VkImageAspectFlags vk_image_aspect_flags_from_vk_format(
  VkFormat format) 
{
  switch (format) 
  {
  case VK_FORMAT_D32_SFLOAT:
  case VK_FORMAT_D16_UNORM:
  case VK_FORMAT_X8_D24_UNORM_PACK32:
    return VK_IMAGE_ASPECT_DEPTH_BIT;
  case VK_FORMAT_D16_UNORM_S8_UINT:
  case VK_FORMAT_D24_UNORM_S8_UINT:
  case VK_FORMAT_D32_SFLOAT_S8_UINT:
    return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
  case VK_FORMAT_S8_UINT:
    return VK_IMAGE_ASPECT_STENCIL_BIT;
  default:
    return VK_IMAGE_ASPECT_COLOR_BIT;
  }
}

// Spec 8.5. Render Pass Load Operations
inline static constexpr VkPipelineStageFlags2 vk_attachment_load_op_stages(
  VkFormat format) 
{
  VkImageAspectFlags aspects = vk_image_aspect_flags_from_vk_format(format);
  VkPipelineStageFlags2 ret{};
  if (aspects & VK_IMAGE_ASPECT_COLOR_BIT)
    ret |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  if (aspects & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT))
    ret |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT;
  return ret;
}

inline static constexpr VkAccessFlags2 vk_attachment_load_op_accesses(
  VkAttachmentLoadOp load_op, VkFormat format) 
{
  VkImageAspectFlags aspects = vk_image_aspect_flags_from_vk_format(format);
  switch (load_op) 
  {
  case VK_ATTACHMENT_LOAD_OP_LOAD: 
  {
    VkAccessFlags2 ret{};
    if (aspects & VK_IMAGE_ASPECT_COLOR_BIT)
      ret |= VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
    if (aspects & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT))
      ret |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    return ret;
  }
  case VK_ATTACHMENT_LOAD_OP_DONT_CARE:
  case VK_ATTACHMENT_LOAD_OP_CLEAR: 
  {
    VkAccessFlags2 ret{};
    if (aspects & VK_IMAGE_ASPECT_COLOR_BIT)
      ret |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    if (aspects & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT))
      ret |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    return ret;
  }
  default:
    return {};
  }
}

// Spec 8.6. Render Pass Store Operations
inline static constexpr VkPipelineStageFlags2 vk_attachment_store_op_stages(
  VkFormat format) 
{
  VkImageAspectFlags aspects = vk_image_aspect_flags_from_vk_format(format);
  VkPipelineStageFlags2 ret{};
  if (aspects & VK_IMAGE_ASPECT_COLOR_BIT)
    ret |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  if (aspects & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT))
    ret |= VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  return ret;
}

inline static constexpr VkAccessFlags2 vk_attachment_store_op_accesses(
  VkAttachmentStoreOp store_op, VkFormat format) 
{
  VkImageAspectFlags aspects = vk_image_aspect_flags_from_vk_format(format);
  switch (store_op) 
  {
  case VK_ATTACHMENT_STORE_OP_DONT_CARE:
  case VK_ATTACHMENT_STORE_OP_STORE: 
  {
    VkAccessFlags2 ret{};
    if (aspects & VK_IMAGE_ASPECT_COLOR_BIT)
      ret |= VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    if (aspects & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT))
      ret |= VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    return ret;
  }
  case VK_ATTACHMENT_STORE_OP_NONE:
  default:
    return {};
  }
}

inline static constexpr VkShaderStageFlags vk_shader_stages_from_vk_pipeline_stages(
  VkPipelineStageFlags2 pipeline_stages) 
{
  VkShaderStageFlags ret = 0;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT)
    ret |= VK_SHADER_STAGE_VERTEX_BIT;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_TESSELLATION_CONTROL_SHADER_BIT)
    ret |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_TESSELLATION_EVALUATION_SHADER_BIT)
    ret |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_GEOMETRY_SHADER_BIT)
    ret |= VK_SHADER_STAGE_GEOMETRY_BIT;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT)
    ret |= VK_SHADER_STAGE_FRAGMENT_BIT;
  if (pipeline_stages & VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT)
    ret |= VK_SHADER_STAGE_COMPUTE_BIT;
  return ret;
}

#endif // VKPP_RG_VK_HELPER_HPP