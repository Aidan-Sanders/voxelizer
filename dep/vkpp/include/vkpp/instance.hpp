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

#ifndef VKPP_INSTANCE_HPP
#define VKPP_INSTANCE_HPP

#include "base.hpp"
#include "ptr.hpp"
#include "volk.h"
#include <memory>
#include <vector>

namespace vkpp {

constexpr const char *kValidationLayers[] = {
  "VK_LAYER_KHRONOS_validation"
};

class instance : public base 
{
private:
  VkInstance m_instance{VK_NULL_HANDLE};
  VkDebugUtilsMessengerEXT m_debug_messenger{VK_NULL_HANDLE};

public:
  static ptr<instance> create(
    const std::vector<const char *> &extensions, 
    bool use_validation_layer = false,
    PFN_vkDebugUtilsMessengerCallbackEXT debug_callback = nullptr);

#ifdef VKPP_ENABLE_GLFW
  static ptr<instance> create_with_glfw_extensions(
    bool use_validation_layer = false,
    PFN_vkDebugUtilsMessengerCallbackEXT debug_callback = nullptr);
#endif

  VkInstance get_handle() const { return m_instance; }

  ~instance() override;
};

} // namespace vkpp

#endif // VKPP_INSTANCE_HPP
