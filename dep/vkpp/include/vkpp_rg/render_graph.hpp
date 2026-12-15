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

#ifdef VKPP_ENABLE_RG

#ifndef VKPP_RG_RENDER_GRAPH_HPP
#define VKPP_RG_RENDER_GRAPH_HPP

#include "interface/render_graph.hpp"

namespace vkpp_rg 
{

using key                  = interface::pool_key;
using parent               = interface::parent_t;

using buffer_view          = interface::buffer_view_t;

using graphics_pass_base   = interface::graphics_pass_base;
using compute_pass_base    = interface::compute_pass_base;
using transfer_pass_base   = interface::transfer_pass_base;
using pass_group_base      = interface::pass_group_base;

using image                = interface::image_alias_base;
using image_output         = interface::output_image_alias;
using managed_image        = interface::managed_image;
using combined_image       = interface::combined_image;
using external_image_base  = interface::external_image_base;

using buffer               = interface::buffer_alias_base;
using buffer_output        = interface::output_buffer_alias;
using managed_buffer       = interface::managed_buffer;
using combined_buffer      = interface::combined_buffer;
using external_buffer_base = interface::external_buffer_base;

using sub_image_size       = interface::sub_image_size;
using render_pass_area     = interface::render_pass_area_t;

using descriptor_index     = interface::descriptor_index_t;

using render_graph_base    = interface::render_graph_base;

} // namespace vkpp_rg

#endif // VKPP_RG_RENDER_GRAPH_HPP 

#endif // VKPP_ENABLE_RG