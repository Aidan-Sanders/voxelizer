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

#ifndef VKPP_PHYSICAL_DEVICE_HPP
#define VKPP_PHYSICAL_DEVICE_HPP

#include "base.hpp"
#include "instance.hpp"
#include "queue_selector.hpp"
#include "volk.h"
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace vkpp 
{
class surface;

struct physical_device_properties_t 
{
  VkPhysicalDeviceProperties vk10{};
  VkPhysicalDeviceVulkan11Properties vk11{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES,
    .pNext = &vk12,
    .deviceUUID = {0},
    .driverUUID = {0},
    .deviceLUID = {0},
    .deviceNodeMask = 0,
    .deviceLUIDValid = VK_FALSE,
    .subgroupSize = 0,
    .subgroupSupportedStages = VK_SHADER_STAGE_ALL,
    .subgroupSupportedOperations = VK_SUBGROUP_FEATURE_BASIC_BIT,
    .subgroupQuadOperationsInAllStages = VK_FALSE,
    .pointClippingBehavior = VK_POINT_CLIPPING_BEHAVIOR_ALL_CLIP_PLANES,
    .maxMultiviewViewCount = 0,
    .maxMultiviewInstanceIndex = 0,
    .protectedNoFault = VK_FALSE,
    .maxPerSetDescriptors = 0,
    .maxMemoryAllocationSize = 0
  };
 
  VkPhysicalDeviceVulkan12Properties vk12{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES,
    .pNext = &vk13,
    .driverID = VK_DRIVER_ID_AMD_PROPRIETARY,
    .driverName = "",
    .driverInfo = "",
    .conformanceVersion = {1, 2, 3, 4},
    .denormBehaviorIndependence = VK_SHADER_FLOAT_CONTROLS_INDEPENDENCE_32_BIT_ONLY,
    .roundingModeIndependence = VK_SHADER_FLOAT_CONTROLS_INDEPENDENCE_32_BIT_ONLY,
    .shaderSignedZeroInfNanPreserveFloat16 = VK_FALSE,
    .shaderSignedZeroInfNanPreserveFloat32 = VK_FALSE,
    .shaderSignedZeroInfNanPreserveFloat64 = VK_FALSE,
    .shaderDenormPreserveFloat16 = VK_FALSE,
    .shaderDenormPreserveFloat32 = VK_FALSE,
    .shaderDenormPreserveFloat64 = VK_FALSE,
    .shaderDenormFlushToZeroFloat16 = VK_FALSE,
    .shaderDenormFlushToZeroFloat32 = VK_FALSE,
    .shaderDenormFlushToZeroFloat64 = VK_FALSE,
    .shaderRoundingModeRTEFloat16 = VK_FALSE,
    .shaderRoundingModeRTEFloat32 = VK_FALSE,
    .shaderRoundingModeRTEFloat64 = VK_FALSE,
    .shaderRoundingModeRTZFloat16 = VK_FALSE,
    .shaderRoundingModeRTZFloat32 = VK_FALSE,
    .shaderRoundingModeRTZFloat64 = VK_FALSE,
    .maxUpdateAfterBindDescriptorsInAllPools = 0,
    .shaderUniformBufferArrayNonUniformIndexingNative = VK_FALSE,
    .shaderSampledImageArrayNonUniformIndexingNative = VK_FALSE,
    .shaderStorageBufferArrayNonUniformIndexingNative = VK_FALSE,
    .shaderStorageImageArrayNonUniformIndexingNative = VK_FALSE,
    .shaderInputAttachmentArrayNonUniformIndexingNative = VK_FALSE,
    .robustBufferAccessUpdateAfterBind = VK_FALSE,
    .quadDivergentImplicitLod = VK_FALSE,
    .maxPerStageDescriptorUpdateAfterBindSamplers = 0,
    .maxPerStageDescriptorUpdateAfterBindUniformBuffers = 0,
    .maxPerStageDescriptorUpdateAfterBindStorageBuffers = 0,
    .maxPerStageDescriptorUpdateAfterBindSampledImages = 0,
    .maxPerStageDescriptorUpdateAfterBindStorageImages = 0,
    .maxPerStageDescriptorUpdateAfterBindInputAttachments = 0,
    .maxPerStageUpdateAfterBindResources = 0,
    .maxDescriptorSetUpdateAfterBindSamplers = 0,
    .maxDescriptorSetUpdateAfterBindUniformBuffers = 0,
    .maxDescriptorSetUpdateAfterBindUniformBuffersDynamic = 0,
    .maxDescriptorSetUpdateAfterBindStorageBuffers = 0,
    .maxDescriptorSetUpdateAfterBindStorageBuffersDynamic = 0,
    .maxDescriptorSetUpdateAfterBindSampledImages = 0,
    .maxDescriptorSetUpdateAfterBindStorageImages = 0,
    .maxDescriptorSetUpdateAfterBindInputAttachments = 0,
    .supportedDepthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT,
    .supportedStencilResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT,
    .independentResolveNone = VK_FALSE,
    .independentResolve = VK_FALSE,
    .filterMinmaxSingleComponentFormats = VK_FALSE,
    .filterMinmaxImageComponentMapping = VK_FALSE,
    .maxTimelineSemaphoreValueDifference = 0,
    .framebufferIntegerColorSampleCounts = VK_SAMPLE_COUNT_1_BIT
  };
  
  VkPhysicalDeviceVulkan13Properties vk13{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES,
    .pNext = nullptr,
    .minSubgroupSize = 0,
    .maxSubgroupSize = 0,
    .maxComputeWorkgroupSubgroups = 0,
    .requiredSubgroupSizeStages = 0,
    .maxInlineUniformBlockSize = 0,
    .maxPerStageDescriptorInlineUniformBlocks = 0,
    .maxPerStageDescriptorUpdateAfterBindInlineUniformBlocks = 0,
    .maxDescriptorSetInlineUniformBlocks = 0,
    .maxDescriptorSetUpdateAfterBindInlineUniformBlocks = 0,
    .maxInlineUniformTotalSize = 0,
    .integerDotProduct8BitUnsignedAccelerated = VK_FALSE,
    .integerDotProduct8BitSignedAccelerated = VK_FALSE,
    .integerDotProduct8BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProduct4x8BitPackedUnsignedAccelerated = VK_FALSE,
    .integerDotProduct4x8BitPackedSignedAccelerated = VK_FALSE,
    .integerDotProduct4x8BitPackedMixedSignednessAccelerated = VK_FALSE,
    .integerDotProduct16BitUnsignedAccelerated = VK_FALSE,
    .integerDotProduct16BitSignedAccelerated = VK_FALSE,
    .integerDotProduct16BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProduct32BitUnsignedAccelerated = VK_FALSE,
    .integerDotProduct32BitSignedAccelerated = VK_FALSE,
    .integerDotProduct32BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProduct64BitUnsignedAccelerated = VK_FALSE,
    .integerDotProduct64BitSignedAccelerated = VK_FALSE,
    .integerDotProduct64BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating8BitUnsignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating8BitSignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating8BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating4x8BitPackedUnsignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating4x8BitPackedSignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating4x8BitPackedMixedSignednessAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating16BitUnsignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating16BitSignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating16BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating32BitUnsignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating32BitSignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating32BitMixedSignednessAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating64BitUnsignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating64BitSignedAccelerated = VK_FALSE,
    .integerDotProductAccumulatingSaturating64BitMixedSignednessAccelerated = VK_FALSE,
    .storageTexelBufferOffsetAlignmentBytes = 0,
    .storageTexelBufferOffsetSingleTexelAlignment = VK_FALSE,
    .uniformTexelBufferOffsetAlignmentBytes = 0,
    .uniformTexelBufferOffsetSingleTexelAlignment = VK_FALSE,
    .maxBufferSize = 0
  };
  
  inline physical_device_properties_t() = default;
  
  inline physical_device_properties_t(const physical_device_properties_t &r)
  : vk10{r.vk10}, vk11{r.vk11}, vk12{r.vk12}, vk13{r.vk13} 
  {
    vk11.pNext = &vk12;
    vk12.pNext = &vk13;
    vk13.pNext = nullptr;
  }

  inline physical_device_properties_t &operator=(const physical_device_properties_t &r) 
  {
    vk10 = r.vk10;
    vk11 = r.vk11;
    vk12 = r.vk12;
    vk13 = r.vk13;
    vk11.pNext = &vk12;
    vk12.pNext = &vk13;
    vk13.pNext = nullptr;
    return *this;
  }
};

struct physical_device_features_t 
{
  VkPhysicalDeviceFeatures vk10{};
  VkPhysicalDeviceVulkan11Features vk11{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
    .pNext = &vk12,
    .storageBuffer16BitAccess = VK_FALSE,
    .uniformAndStorageBuffer16BitAccess = VK_FALSE,
    .storagePushConstant16 = VK_FALSE,
    .storageInputOutput16 = VK_FALSE,
    .multiview = VK_FALSE,
    .multiviewGeometryShader = VK_FALSE,
    .multiviewTessellationShader = VK_FALSE,
    .variablePointersStorageBuffer = VK_FALSE,
    .variablePointers = VK_FALSE,
    .protectedMemory = VK_FALSE,
    .samplerYcbcrConversion = VK_FALSE,
    .shaderDrawParameters = VK_FALSE
  };
  
  VkPhysicalDeviceVulkan12Features vk12{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
    .pNext = &vk13,
    .samplerMirrorClampToEdge = VK_FALSE,
    .drawIndirectCount = VK_FALSE,
    .storageBuffer8BitAccess = VK_FALSE,
    .uniformAndStorageBuffer8BitAccess = VK_FALSE,
    .storagePushConstant8 = VK_FALSE,
    .shaderBufferInt64Atomics = VK_FALSE,
    .shaderSharedInt64Atomics = VK_FALSE,
    .shaderFloat16 = VK_FALSE,
    .shaderInt8 = VK_FALSE,
    .descriptorIndexing = VK_FALSE,
    .shaderInputAttachmentArrayDynamicIndexing = VK_FALSE,
    .shaderUniformTexelBufferArrayDynamicIndexing = VK_FALSE,
    .shaderStorageTexelBufferArrayDynamicIndexing = VK_FALSE,
    .shaderUniformBufferArrayNonUniformIndexing = VK_FALSE,
    .shaderSampledImageArrayNonUniformIndexing = VK_FALSE,
    .shaderStorageBufferArrayNonUniformIndexing = VK_FALSE,
    .shaderStorageImageArrayNonUniformIndexing = VK_FALSE,
    .shaderInputAttachmentArrayNonUniformIndexing = VK_FALSE,
    .shaderUniformTexelBufferArrayNonUniformIndexing = VK_FALSE,
    .shaderStorageTexelBufferArrayNonUniformIndexing = VK_FALSE,
    .descriptorBindingUniformBufferUpdateAfterBind = VK_FALSE,
    .descriptorBindingSampledImageUpdateAfterBind = VK_FALSE,
    .descriptorBindingStorageImageUpdateAfterBind = VK_FALSE,
    .descriptorBindingStorageBufferUpdateAfterBind = VK_FALSE,
    .descriptorBindingUniformTexelBufferUpdateAfterBind = VK_FALSE,
    .descriptorBindingStorageTexelBufferUpdateAfterBind = VK_FALSE,
    .descriptorBindingUpdateUnusedWhilePending = VK_FALSE,
    .descriptorBindingPartiallyBound = VK_FALSE,
    .descriptorBindingVariableDescriptorCount = VK_FALSE,
    .runtimeDescriptorArray = VK_FALSE,
    .samplerFilterMinmax = VK_FALSE,
    .scalarBlockLayout = VK_FALSE,
    .imagelessFramebuffer = VK_FALSE,
    .uniformBufferStandardLayout = VK_FALSE,
    .shaderSubgroupExtendedTypes = VK_FALSE,
    .separateDepthStencilLayouts = VK_FALSE,
    .hostQueryReset = VK_FALSE,
    .timelineSemaphore = VK_FALSE,
    .bufferDeviceAddress = VK_FALSE,
    .bufferDeviceAddressCaptureReplay = VK_FALSE,
    .bufferDeviceAddressMultiDevice = VK_FALSE,
    .vulkanMemoryModel = VK_FALSE,
    .vulkanMemoryModelDeviceScope = VK_FALSE,
    .vulkanMemoryModelAvailabilityVisibilityChains = VK_FALSE,
    .shaderOutputViewportIndex = VK_FALSE,
    .shaderOutputLayer = VK_FALSE,
    .subgroupBroadcastDynamicId = VK_FALSE
  };

  
  VkPhysicalDeviceVulkan13Features vk13{
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
    .pNext = nullptr,
    .robustImageAccess = VK_FALSE,
    .inlineUniformBlock = VK_FALSE,
    .descriptorBindingInlineUniformBlockUpdateAfterBind = VK_FALSE,
    .pipelineCreationCacheControl = VK_FALSE,
    .privateData = VK_FALSE,
    .shaderDemoteToHelperInvocation = VK_FALSE,
    .shaderTerminateInvocation = VK_FALSE,
    .subgroupSizeControl = VK_FALSE,
    .computeFullSubgroups = VK_FALSE,
    .synchronization2 = VK_FALSE,
    .textureCompressionASTC_HDR = VK_FALSE,
    .shaderZeroInitializeWorkgroupMemory = VK_FALSE,
    .dynamicRendering = VK_FALSE,
    .shaderIntegerDotProduct = VK_FALSE,
    .maintenance4 = VK_FALSE
  };
  
  inline physical_device_features_t() = default;
  
  inline physical_device_features_t(const physical_device_features_t &r)
  : vk10{r.vk10}, vk11{r.vk11}, vk12{r.vk12}, vk13{r.vk13} {
    vk11.pNext = &vk12;
    vk12.pNext = &vk13;
    vk13.pNext = nullptr;
  }

  inline physical_device_features_t &operator=(const physical_device_features_t &r) {
    vk10 = r.vk10;
    vk11 = r.vk11;
    vk12 = r.vk12;
    vk13 = r.vk13;
    vk11.pNext = &vk12;
    vk12.pNext = &vk13;
    vk13.pNext = nullptr;
    return *this;
  }
};

class physical_device : public base
{
private:
  ptr<instance> m_instance_ptr;
  VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};
  VkPhysicalDeviceMemoryProperties m_memory_properties{};
  physical_device_features_t m_features;
  physical_device_properties_t m_properties;
  std::vector<VkQueueFamilyProperties> m_queue_family_properties;
  std::map<std::string, uint32_t> m_extensions;

public:
  physical_device(const ptr<instance> &instance, VkPhysicalDevice physical_device);

  inline ~physical_device() override = default;

  static std::vector<ptr<physical_device>> fetch(const ptr<instance> &instance);

  inline const ptr<instance> &get_instance_ptr() const { return m_instance_ptr; }

  inline VkPhysicalDevice get_handle() const { return m_physical_device; }

  inline const physical_device_properties_t &get_properties() const { return m_properties; }

  inline const physical_device_features_t &get_features() const { return m_features; }

  inline const VkPhysicalDeviceMemoryProperties &get_memory_properties() const { return m_memory_properties; }

  inline const std::vector<VkQueueFamilyProperties> &get_queue_family_properties() const {
    return m_queue_family_properties;
  }

  bool get_extension_support(const std::string &extension_name, uint32_t *p_version = nullptr) const;

  bool get_queue_support(const queue_selector_func &queue_selector_func) const;

  physical_device_features_t get_default_features() const;

#ifdef VKPP_ENABLE_GLFW
  bool get_queue_surface_support(uint32_t queue_family_index, const ptr<surface> &surface) const;
#endif
};

} // namespace vkpp

#endif // VKPP_PHYSICAL_DEVICE_HPP
