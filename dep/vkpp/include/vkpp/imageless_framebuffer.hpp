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

#ifndef VKPP_IMAGELESS_FRAMEBUFFER_HPP
#define VKPP_IMAGELESS_FRAMEBUFFER_HPP

#include "framebuffer_base.hpp"
#include "image_view.hpp"

namespace vkpp {

class imageless_framebuffer : public framebuffer_base 
{
public:
  static ptr<imageless_framebuffer> create(
    const ptr<render_pass> &render_pass,
    const std::vector<VkFramebufferAttachmentImageInfo> &attachment_image_infos,
    const VkExtent2D &extent, 
    uint32_t layers = 1);

  static ptr<imageless_framebuffer> create(
    const ptr<render_pass> &render_pass,
    const std::vector<VkFramebufferAttachmentImageInfo> &attachment_image_infos);

  static ptr<imageless_framebuffer> create(
    const ptr<render_pass> &render_pass,
    const std::vector<ptr<image_view>> &template_image_views);

  static ptr<imageless_framebuffer> create(
    const ptr<render_pass> &render_pass,
    const std::vector<ptr<image_base>> &template_images);

  ~imageless_framebuffer() override = default;
};

} // namespace vkpp

#endif // VKPP_IMAGELESS_FRAMEBUFFER_HPP
