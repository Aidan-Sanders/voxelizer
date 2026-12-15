# Buffer Base Class

The `buffer_base` class in the VKPP library serves as a base class for managing Vulkan buffer resources. It provides essential functionality for handling buffer properties, memory barriers, and access control within the Vulkan API.

## Class Definition
```cpp
class buffer_base : public device_object_base
```

## Member Variables

- `VkBuffer m_buffer{VK_NULL_HANDLE}`: The Vulkan buffer handle.

- `VkBufferUsageFlags m_usage{}`: Flags that specify how the buffer can be used.

- `VkDeviceSize m_size{0}`: The size of the buffer in bytes.

## Public Member Functions
### Accessors

`get_handle`
```cpp
VkBuffer get_handle() const;
```
Returns the Vulkan buffer handle.

**Returns**:

- The Vulkan buffer handle (`VkBuffer`).

-----------------------------

`get_size`

```cpp
VkDeviceSize get_size() const;
```
Returns the size of the buffer.

`Returns`:
- The size of the buffer in bytes.

-----------------------------

`get_usage`

```cpp
VkBufferUsageFlags get_usage() const;
```
Returns the usage flags of the buffer.

**Returns**:

- The buffer usage flags (`VkBufferUsageFlags`).

-----------------------------

### Memory Barrier Functions

`get_memory_barriers`

```cpp
std::vector<VkBufferMemoryBarrier> get_memory_barriers(
    const std::vector<buffer_subresource_range_t> &regions,
    VkAccessFlags src_access_mask, 
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates a list of memory barriers for the specified subresource ranges.

**Parameters**:

- `regions`: A vector of subresource ranges (`buffer_subresource_range_t`) for which to create barriers.

- `src_access_mask`: Source access flags for the barriers.

- `dst_access_mask`: Destination access flags for the barriers.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A vector of `VkBufferMemoryBarrier` representing the created memory barriers.

-----------------------------

`get_src_memory_barriers`

```cpp
std::vector<VkBufferMemoryBarrier> get_src_memory_barriers(
    const std::vector<VkBufferCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates source memory barriers for specified buffer copy regions.

**Parameters**:

- `regions`: A vector of buffer copy regions (`VkBufferCopy`).

- `src_access_mask`: Source access flags for the barriers.

- `dst_access_mask`: Destination access flags for the barriers.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A vector of `VkBufferMemoryBarrier` for source memory barriers.

-----------------------------

`get_dst_memory_barriers`

```cpp
std::vector<VkBufferMemoryBarrier> get_dst_memory_barriers(
    const std::vector<VkBufferCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```

Generates destination memory barriers for specified buffer copy regions.

**Parameters**:

- `regions`: A vector of buffer copy regions (`VkBufferCopy`).

- `src_access_mask`: Source access flags for the barriers.

- `dst_access_mask`: Destination access flags for the barriers.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A vector of `VkBufferMemoryBarrier` for destination memory barriers.

-----------------------------

`get_src_memory_barriers`

```cpp
std::vector<VkBufferMemoryBarrier> get_src_memory_barriers(
    const std::vector<VkBufferImageCopy> &regions,
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates source memory barriers for specified buffer-image copy regions.

**Parameters**:

- `regions`: A vector of buffer-image copy regions (`VkBufferImageCopy`).

- `src_access_mask`: Source access flags for the barriers.

- `dst_access_mask`: Destination access flags for the barriers.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A vector of `VkBufferMemoryBarrier` for source memory barriers.

-----------------------------

### Single Memory Barrier Functions

`get_memory_barrier`

```cpp
VkBufferMemoryBarrier get_memory_barrier(
    const buffer_subresource_range_t &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates a memory barrier for a specific buffer subresource range.

**Parameters**:

- `region`: The subresource range for which to create the barrier.

- `src_access_mask`: Source access flags for the barrier.

- `dst_access_mask`: Destination access flags for the barrier.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A `VkBufferMemoryBarrier` representing the created memory barrier.

-----------------------------

`get_src_memory_barrier`

```cpp
VkBufferMemoryBarrier get_src_memory_barrier(
    const VkBufferCopy &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates a source memory barrier for a specified buffer copy region.

**Parameters**:

- `region`: The buffer copy region (`VkBufferCopy`).

- `src_access_mask`: Source access flags for the barrier.

- `dst_access_mask`: Destination access flags for the barrier.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A `VkBufferMemoryBarrier` representing the created source memory barrier.

-----------------------------

`get_dst_memory_barrier`

```cpp
VkBufferMemoryBarrier get_dst_memory_barrier(
    const VkBufferCopy &region, 
    VkAccessFlags src_access_mask,
    VkAccessFlags dst_access_mask,
    uint32_t src_queue_family = VK_QUEUE_FAMILY_IGNORED,
    uint32_t dst_queue_family = VK_QUEUE_FAMILY_IGNORED) const;
```
Generates a destination memory barrier for a specified buffer copy region.

**Parameters**:

- `region`: The buffer copy region (`VkBufferCopy`).

- `src_access_mask`: Source access flags for the barrier.

- `dst_access_mask`: Destination access flags for the barrier.

- `src_queue_family`: Source queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

- `dst_queue_family`: Destination queue family index (default: `VK_QUEUE_FAMILY_IGNORED`).

**Returns**:

- A `VkBufferMemoryBarrier` representing the created destination memory barrier.