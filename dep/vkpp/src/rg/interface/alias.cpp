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

#include <vkpp_rg/interface/alias.hpp>
#include <vkpp_rg/interface/input.hpp>
#include <vkpp_rg/interface/resource.hpp>

namespace vkpp_rg::interface {

raw_image_alias::raw_image_alias(const image_base *image) 
: image_alias_base(alias_state::k_raw, image->get_global_key()) {}

output_image_alias::output_image_alias(const image_input *image_input)
: image_alias_base(alias_state::k_output, image_input->get_global_key()) {}

raw_buffer_alias::raw_buffer_alias(const buffer_base *buffer) 
: buffer_alias_base(alias_state::k_raw, buffer->get_global_key()) {}

output_buffer_alias::output_buffer_alias(const buffer_input *buffer_input)
: buffer_alias_base(alias_state::k_output, buffer_input->get_global_key()) {}

} // namespace vkpp_rg::interface