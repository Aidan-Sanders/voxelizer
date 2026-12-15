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

#ifndef VKPP_SAMPLER_HPP
#define VKPP_SAMPLER_HPP

#include "device_object_base.hpp"

namespace vkpp {

class sampler : public device_object_base 
{
private:
  ptr<device> m_device_ptr;

  VkSampler m_sampler{VK_NULL_HANDLE};

public:
  static ptr<sampler> create(
    const ptr<device> &device, 
    const VkSamplerCreateInfo &create_info);

  static ptr<sampler> create(
    const ptr<device> &device, 
    VkFilter filter, 
    VkSamplerAddressMode address_mode,
    VkSamplerMipmapMode mipmap_mode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
    float max_lod = VK_LOD_CLAMP_NONE, 
    bool request_anisotropy = false, 
    float max_anisotropy = 1.0f);

  static ptr<sampler> create_clamp_to_border(
    const ptr<device> &device, 
    VkFilter filter, 
    VkBorderColor border_color,
    VkSamplerMipmapMode mipmap_mode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
    float max_lod = VK_LOD_CLAMP_NONE, 
    bool request_anisotropy = false,
    float max_anisotropy = 1.0f);

  VkSampler get_handle() const { return m_sampler; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; };

  ~sampler() override;
};

} // namespace vkpp

#endif // VKPP_SAMPLER_HPP