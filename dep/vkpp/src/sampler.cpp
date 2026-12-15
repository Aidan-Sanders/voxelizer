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

#include "vkpp/sampler.hpp"

namespace vkpp {

ptr<sampler> sampler::create(
  const ptr<device> &device, 
  const VkSamplerCreateInfo &create_info) 
{
  auto ret = std::make_shared<sampler>();
  ret->m_device_ptr = device;
  if (vkCreateSampler(
    device->get_handle(), 
    &create_info, 
    nullptr, 
    &ret->m_sampler) != VK_SUCCESS)
    return nullptr;

  return ret;
}

ptr<sampler> sampler::create(
  const ptr<device> &device, 
  VkFilter filter, 
  VkSamplerAddressMode address_mode,
  VkSamplerMipmapMode mipmap_mode, 
  float max_lod, 
  bool request_anisotropy,
  float max_anisotropy) 
{
  VkSamplerCreateInfo create_info = {};
  create_info.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  create_info.magFilter    = filter;
  create_info.minFilter    = filter;
  create_info.mipmapMode   = mipmap_mode;
  create_info.addressModeU = address_mode;
  create_info.addressModeV = address_mode;
  create_info.addressModeW = address_mode;
  create_info.mipLodBias   = 0.0f;
  create_info.compareOp    = VK_COMPARE_OP_NEVER;
  create_info.minLod       = 0.0f;
  create_info.maxLod       = max_lod;
  if (device->get_enabled_features().vk10.samplerAnisotropy) 
  {
    create_info.anisotropyEnable = request_anisotropy ? VK_TRUE : VK_FALSE;
    create_info.maxAnisotropy    = max_anisotropy;
  } 
  else 
  {
    create_info.anisotropyEnable = VK_FALSE;
    create_info.maxAnisotropy    = 1.0;
  }
  create_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
  return create(device, create_info);
}

sampler::~sampler() 
{
  if (m_sampler)
    vkDestroySampler(m_device_ptr->get_handle(), m_sampler, nullptr);
}

ptr<sampler> sampler::create_clamp_to_border(
  const ptr<device> &device, 
  VkFilter filter, 
  VkBorderColor border_color,
  VkSamplerMipmapMode mipmap_mode, 
  float max_lod, 
  bool request_anisotropy,
  float max_anisotropy) 
{
  VkSamplerCreateInfo create_info = {};
  create_info.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  create_info.magFilter    = filter;
  create_info.minFilter    = filter;
  create_info.mipmapMode   = mipmap_mode;
  create_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
  create_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
  create_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
  create_info.borderColor  = border_color;
  create_info.mipLodBias   = 0.0f;
  create_info.compareOp    = VK_COMPARE_OP_NEVER;
  create_info.minLod       = 0.0f;
  create_info.maxLod       = max_lod;
  if (device->get_enabled_features().vk10.samplerAnisotropy) 
  {
    create_info.anisotropyEnable = request_anisotropy ? VK_TRUE : VK_FALSE;
    create_info.maxAnisotropy    = max_anisotropy;
  } 
  else 
  {
    create_info.maxAnisotropy    = 1.0;
    create_info.anisotropyEnable = VK_FALSE;
  }
  return create(device, create_info);
}

} // namespace vkpp