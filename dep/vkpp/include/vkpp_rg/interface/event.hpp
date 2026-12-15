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

#pragma once

#ifndef VKPP_RG_EVENT_HPP
#define VKPP_RG_EVENT_HPP

namespace vkpp_rg::interface 
{

enum class event 
{
  k_canvas_resized,

  k_result_changed,

  k_pass_changed,

  k_resource_changed,

  k_render_area_changed,

  k_update_pipeline,

  k_input_changed,
  k_descriptor_changed,
  k_attachment_changed,
  
  k_image_resized,
  k_image_load_op_changed,
  
  k_buffer_resized,
  k_buffer_mapped_changed,

  k_external_stage_changed,
  k_external_access_changed,
  k_external_image_layout_changed,
  k_external_sync_changed,
};

}

#endif // VKPP_EVENT_HPP