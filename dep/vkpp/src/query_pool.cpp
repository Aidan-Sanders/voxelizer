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

#include "vkpp/query_pool.hpp"

namespace vkpp {

ptr<query_pool> query_pool::create(
  const ptr<device> &device, 
  VkQueryType query_type, 
  uint32_t query_count,
  VkQueryPipelineStatisticFlags pipeline_statistics) 
{
  auto ret = std::make_shared<query_pool>();
  ret->m_device_ptr = device;
  ret->m_count = query_count;

  VkQueryPoolCreateInfo info = {};
  info.sType              = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
  info.queryType          = query_type;
  info.queryCount         = query_count;
  info.pipelineStatistics = pipeline_statistics;
  if (vkCreateQueryPool(device->get_handle(), &info, nullptr, &ret->m_query_pool) != VK_SUCCESS)
    return nullptr;

  return ret;
}

query_pool::~query_pool() 
{
  if (m_query_pool)
    vkDestroyQueryPool(m_device_ptr->get_handle(), m_query_pool, nullptr);
}

VkResult query_pool::get_results(
  uint32_t first_query, 
  uint32_t query_count, 
  size_t data_size, 
  void *data,
  VkDeviceSize stride, 
  VkQueryResultFlags flags) const 
{
  return vkGetQueryPoolResults(
    m_device_ptr->get_handle(), 
    m_query_pool, 
    first_query, 
    query_count, 
    data_size, 
    data,
    stride, flags);
}

VkResult query_pool::get_results64(
  uint32_t first_query, 
  uint32_t query_count, 
  uint64_t *data,
  VkQueryResultFlags flags) const 
{
  return vkGetQueryPoolResults(
    m_device_ptr->get_handle(), 
    m_query_pool, 
    first_query, 
    query_count,
    query_count * sizeof(uint64_t), 
    (void *)data, sizeof(uint64_t),
    flags | VK_QUERY_RESULT_64_BIT);
}

VkResult query_pool::get_results32(
  uint32_t first_query, 
  uint32_t query_count, 
  uint32_t *data,
  VkQueryResultFlags flags) const 
{
  return vkGetQueryPoolResults(
    m_device_ptr->get_handle(), 
    m_query_pool, 
    first_query, 
    query_count,
    query_count * sizeof(uint32_t), 
    (void *)data, sizeof(uint32_t),
    flags & (~VK_QUERY_RESULT_64_BIT));
}

VkResult query_pool::get_results(
  size_t data_size, 
  void *data, 
  VkDeviceSize stride, 
  VkQueryResultFlags flags) const 
{
  return get_results(0, m_count, data_size, data, stride, flags);
}

VkResult query_pool::get_results64(
  uint64_t *data, 
  VkQueryResultFlags flags) const 
{
  return get_results64(0, m_count, data, flags);
}

VkResult query_pool::get_results32(
  uint32_t *data, 
  VkQueryResultFlags flags) const 
{
  return get_results32(0, m_count, data, flags);
}

} // namespace vkpp