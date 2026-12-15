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

#ifndef VKPP_RG_RESOURCE_USAGE_HPP
#define VKPP_RG_RESOURCE_USAGE_HPP

#include "resource.hpp"

namespace vkpp_rg {

enum class usage 
{
  k_color_attachment_w,
  k_color_attachment_rw,

  k_depth_attachment_r,
  k_depth_attachment_rw,
  
  k_input_attachment,
  
  k_sampled_image,

  k_storage_image_r,
  k_storage_image_w,
  k_storage_image_rw,
  
  k_uniform_buffer,

  k_storage_buffer_r,
  k_storage_buffer_w,
  k_storage_buffer_rw,
  
  k_index_buffer,
  k_vertex_buffer,
  k_draw_indirect_buffer,

  k_transfer_image_src,
  k_transfer_image_dst,
  k_transfer_buffer_src,
  k_transfer_buffer_dst,

  k_acceleration_structure_r,
  ___USAGE_NUM
};

} // namespace vkpp_rg

namespace vkpp_rg::interface {

struct usage_info_t 
{
  VkAccessFlags2 read_access_flags, write_access_flags;

  resource_type res_type;
  VkFlags resource_creation_usages;
  VkImageLayout image_layout;

  VkPipelineStageFlags2 specified_pipeline_stages;
  VkPipelineStageFlags2 optional_pipeline_stages;

  bool is_descriptor;
  VkDescriptorType descriptor_type;
};

inline constexpr VkPipelineStageFlags2 PIPELINE_STAGE_ALL_SHADERS_BIT =
  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | 
  VK_PIPELINE_STAGE_2_TESSELLATION_CONTROL_SHADER_BIT |
  VK_PIPELINE_STAGE_2_TESSELLATION_EVALUATION_SHADER_BIT | 
  VK_PIPELINE_STAGE_2_GEOMETRY_SHADER_BIT |
  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | 
  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

template <usage> 
inline constexpr usage_info_t k_usage_info{};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_color_attachment_w> = {
  0,
  VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
  VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_color_attachment_rw> = {
  VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT,
  VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
  VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_depth_attachment_r> = {
  VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
  0,
  resource_type::k_image,
  VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
  VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
  VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_depth_attachment_rw> = {
  VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
  VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
  VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
  VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
  VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_input_attachment> = {
  VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT,
  0,
  resource_type::k_image,
  VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
  0,
  true,
  VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_sampled_image> = {
  VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,      0, resource_type::k_image,           VK_IMAGE_USAGE_SAMPLED_BIT,
  VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, PIPELINE_STAGE_ALL_SHADERS_BIT, true,
  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_image_r> = {
  VK_ACCESS_2_SHADER_STORAGE_READ_BIT, //
  0,
  resource_type::k_image,
  VK_IMAGE_USAGE_STORAGE_BIT,
  VK_IMAGE_LAYOUT_GENERAL,
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_IMAGE};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_image_w> = {
  0,
  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_STORAGE_BIT,
  VK_IMAGE_LAYOUT_GENERAL,
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_IMAGE};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_image_rw> = {
  VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_STORAGE_BIT,
  VK_IMAGE_LAYOUT_GENERAL,
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_IMAGE};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_uniform_buffer> = {
  VK_ACCESS_2_UNIFORM_READ_BIT, //
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
  {},
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_buffer_r> = {
  VK_ACCESS_2_SHADER_STORAGE_READ_BIT, //
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
  {},
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_buffer_w> = {
  0, //
  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
  {},
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_storage_buffer_rw> = {
  VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
  VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
  {},
  0,
  PIPELINE_STAGE_ALL_SHADERS_BIT,
  true,
  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_vertex_buffer> = {
  VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT,
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
  {},
  VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_index_buffer> = {
  VK_ACCESS_2_INDEX_READ_BIT, //
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
  {},
  VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_draw_indirect_buffer> = {
  VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT, //
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
  {},
  VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_transfer_image_src> = {
  VK_ACCESS_2_TRANSFER_READ_BIT, //
  0,
  resource_type::k_image,
  VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
  VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
  0,
  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT, // Copy or Blit as SRC
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_transfer_image_dst> = {
  0, //
  VK_ACCESS_2_TRANSFER_WRITE_BIT,
  resource_type::k_image,
  VK_IMAGE_USAGE_TRANSFER_DST_BIT,
  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
  0,
  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_BLIT_BIT |
  VK_PIPELINE_STAGE_2_CLEAR_BIT, // Copy, Blit, Clear as DST
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_transfer_buffer_src> = {
  VK_ACCESS_2_TRANSFER_READ_BIT, //
  0,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
  {},
  VK_PIPELINE_STAGE_2_COPY_BIT, // ONLY Copy as SRC
  0,
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_transfer_buffer_dst> = {
  0, //
  VK_ACCESS_2_TRANSFER_WRITE_BIT,
  resource_type::k_buffer,
  VK_BUFFER_USAGE_TRANSFER_DST_BIT,
  {},
  0,
  VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_CLEAR_BIT, // Copy or Fill as DST
  false,
  {}};

template <>
inline constexpr usage_info_t k_usage_info<usage::k_acceleration_structure_r> = {
  .read_access_flags = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR,
  .write_access_flags = 0,
  .res_type = resource_type::k_buffer,
  .resource_creation_usages = 0,
  .image_layout = {},
  .specified_pipeline_stages = 0,
  .optional_pipeline_stages =
  PIPELINE_STAGE_ALL_SHADERS_BIT | VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_COPY_BIT_KHR,
  .is_descriptor = true,
  .descriptor_type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR};

template <typename _index_sequence> 
class usage_info_table;

template <std::size_t... _indices> 
class usage_info_table<std::index_sequence<_indices...>> 
{
private:
  inline static constexpr usage_info_t k_arr[] = {(k_usage_info<(usage)_indices>)...};

public:
  inline constexpr const usage_info_t &operator[](usage u) const { return k_arr[(std::size_t)u]; }
};

inline constexpr usage_info_table<std::make_index_sequence<(std::size_t)usage::___USAGE_NUM>> k_usage_info_table{};

// Is Descriptor
template <usage usage> 
inline constexpr bool k_usage_is_descriptor = k_usage_info<usage>.is_descriptor;

inline constexpr bool usage_is_descriptor(usage u) { return k_usage_info_table[u].is_descriptor; }

// Get Descriptor Type
template <usage usage> 
inline constexpr VkDescriptorType k_usage_get_descriptor_type = k_usage_info<usage>.descriptor_type;

inline constexpr VkDescriptorType usage_get_descriptor_type(usage u) { return k_usage_info_table[u].descriptor_type; }

// Get Read Access Flags
template <usage usage> 
inline constexpr VkAccessFlags2 k_usage_get_read_access_flags = k_usage_info<usage>.read_access_flags;

inline constexpr VkAccessFlags2 usage_get_read_access_flags(usage u) 
{
  return k_usage_info_table[u].read_access_flags;
}

// Get Write Access Flags
template <usage usage> 
inline constexpr VkAccessFlags2 k_usage_get_write_access_flags = k_usage_info<usage>.write_access_flags;

inline constexpr VkAccessFlags2 usage_get_write_access_flags(usage u) 
{
  return k_usage_info_table[u].write_access_flags;
}

// Get Access Flags
template <usage usage>
inline constexpr VkAccessFlags2 k_usage_get_access_flags =
  k_usage_get_read_access_flags<usage> | 
  k_usage_get_write_access_flags<usage>;

inline constexpr VkAccessFlags2 usage_get_access_flags(usage u) 
{
  return usage_get_read_access_flags(u) 
       | usage_get_write_access_flags(u);
}

// Is Read-Only
template <usage usage> 
inline constexpr bool k_usage_is_read_only = k_usage_get_write_access_flags<usage> == 0;

inline constexpr bool usage_is_read_only(usage u) { return usage_get_write_access_flags(u) == 0; }

// Is For Buffer
template <usage usage> 
inline constexpr bool k_usage_for_buffer = k_usage_info<usage>.res_type == resource_type::k_buffer;

inline constexpr bool usage_for_buffer(usage u) 
{
  return k_usage_info_table[u].res_type == resource_type::k_buffer;
}

// Is For Image
template <usage usage> 
inline constexpr bool k_usage_for_image = k_usage_info<usage>.res_type == resource_type::k_image;

inline constexpr bool usage_for_image(usage u) 
{
  return k_usage_info_table[u].res_type == resource_type::k_image;
}

// Is Color Attachment
template <usage usage>
inline constexpr bool k_usage_is_color_attachment = usage == usage::k_color_attachment_w 
                                                          || usage == usage::k_color_attachment_rw;

inline constexpr bool usage_is_color_attachment(usage u) 
{
  return u == usage::k_color_attachment_w || u == usage::k_color_attachment_rw;
}

// Is Depth Attachment
template <usage usage>
inline constexpr bool k_usage_is_depth_attachment = usage == usage::k_depth_attachment_r 
                                                          || usage == usage::k_depth_attachment_rw;

inline constexpr bool usage_is_depth_attachment(usage u) 
{
  return u == usage::k_depth_attachment_r || u == usage::k_depth_attachment_rw;
}

// Is Attachment
template <usage usage>
inline constexpr bool k_usage_is_attachment = k_usage_is_color_attachment<usage> 
                                           || k_usage_is_depth_attachment<usage> 
                                           || usage == usage::k_input_attachment;

inline constexpr bool usage_is_attachment(usage u) 
{
  return usage_is_color_attachment(u) 
      || usage_is_depth_attachment(u) 
      || u == usage::k_input_attachment;
}

// Has Specified Pipeline Stages
template <usage usage>
inline constexpr bool k_usage_has_specified_pipeline_stages = k_usage_info<usage>.specified_pipeline_stages;

inline constexpr bool usage_has_specified_pipeline_stages(usage u) 
{
  return k_usage_info_table[u].specified_pipeline_stages;
}

// Get Specified Pipeline Stages
template <usage usage>
inline constexpr VkPipelineStageFlags2 k_usage_get_specified_pipeline_stages = k_usage_info<usage>.specified_pipeline_stages;

inline constexpr VkPipelineStageFlags2 usage_get_specified_pipeline_stages(usage u) 
{
  return k_usage_info_table[u].specified_pipeline_stages;
}

// Get Optional Pipeline Stages
template <usage usage>
inline constexpr VkPipelineStageFlags2 k_usage_get_optional_pipeline_stages = k_usage_info<usage>.optional_pipeline_stages;

inline constexpr VkPipelineStageFlags2 usage_get_optional_pipeline_stages(usage u) 
{
  return k_usage_info_table[u].optional_pipeline_stages;
}

// Get Image Layout
template <usage usage> 
inline constexpr VkImageLayout k_usage_get_image_layout = k_usage_info<usage>.image_layout;

inline constexpr VkImageLayout usage_get_image_layout(usage u) { return k_usage_info_table[u].image_layout; }

// Get Resource Creation Usages
template <usage usage> 
inline constexpr VkFlags k_usage_get_creation_usages = k_usage_info<usage>.resource_creation_usages;

inline constexpr VkFlags usage_get_creation_usages(usage u) { return k_usage_info_table[u].resource_creation_usages; }

} // namespace vkpp_rg::interface

#endif // VKPP_RG_RESOURCE_USAGE_HPP