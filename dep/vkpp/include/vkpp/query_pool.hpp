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

#ifndef VKPP_QUERY_POOL_HPP
#define VKPP_QUERY_POOL_HPP

#include "device_object_base.hpp"

namespace vkpp {
  
class query_pool : public device_object_base 
{
private:
  ptr<device> m_device_ptr;
  VkQueryPool m_query_pool{VK_NULL_HANDLE};
  uint32_t m_count{0};

public:
  static ptr<query_pool> create(
    const ptr<device> &device, 
    VkQueryType query_type, 
    uint32_t query_count,
    VkQueryPipelineStatisticFlags pipeline_statistics = 0);

  VkResult get_results(
    uint32_t first_query, 
    uint32_t query_count, 
    size_t data_size, 
    void *data, 
    VkDeviceSize stride,
    VkQueryResultFlags flags) const;
  
  VkResult get_results(
    size_t data_size, 
    void *data, 
    VkDeviceSize stride, 
    VkQueryResultFlags flags) const;

  VkResult get_results64(
    uint32_t first_query, 
    uint32_t query_count, 
    uint64_t *data, 
    VkQueryResultFlags flags) const;
  
  VkResult get_results64(
    uint64_t *data, 
    VkQueryResultFlags flags) const;

  VkResult get_results32(
    uint32_t first_query, 
    uint32_t query_count, 
    uint32_t *data, 
    VkQueryResultFlags flags) const;

  VkResult get_results32(
    uint32_t *data, 
    VkQueryResultFlags flags) const;

  VkQueryPool get_handle() const { return m_query_pool; }

  uint32_t get_count() const { return m_count; }

  const ptr<device> &get_device_ptr() const override { return m_device_ptr; };

  ~query_pool() override;
};

} // namespace vkpp

#endif // VKPP_QUERY_POOL_HPP
