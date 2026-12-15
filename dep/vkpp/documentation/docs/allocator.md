# Allocator Class

The `allocator` class in the VKPP library is responsible for managing Vulkan memory allocation using the Vulkan Memory Allocator (VMA) library. It provides functionality to create and manage an allocator for efficient memory management of Vulkan resources.

## Class Definition

```cpp
class allocator : public device_object_base
```

## Member Variables

- `ptr<device> m_device_ptr`: A smart pointer to the Vulkan device associated with this allocator.

- `VmaAllocator m_allocator`: The handle to the Vulkan memory allocator.

## Public Member Functions
#### Static Functions

`create_handle`
```cpp
static VmaAllocator create_handle(const ptr<device> &device_ptr, const VmaAllocatorCreateInfo &create_info);
```
Creates a VMA allocator handle based on the provided device and allocator creation information.

**Parameters**:

- `device_ptr`: A smart pointer to the Vulkan device.

- `create_info`: A structure containing parameters for creating the allocator.

**Returns**:

- `VmaAllocator`: The created allocator handle, or `VK_NULL_HANDLE` if creation fails.

-----------------------------

`create`
```cpp
static ptr<allocator> create(const ptr<device> &device_ptr, const VmaAllocatorCreateInfo &create_info);
```
Creates a new `allocator` instance using the provided device and allocator creation information.

**Parameters**

- `device_ptr`: A smart pointer to the Vulkan device.

- `create_info`: A structure containing parameters for creating the allocator.

**returns**:

- A smart pointer to the newly created `allocator`, or `nullptr` if creation fails.

`create` (with flags)
```cpp
inline static ptr<allocator> create(const ptr<device> &device_ptr, VmaAllocatorCreateFlags flags);
```
Creates an allocator instance with specified flags.

**Parameters**:

- `device_ptr`: A smart pointer to the Vulkan device.

- `flags`: Flags that control allocator creation.

**Returns**:

- A smart pointer to the created `allocator`.

-----------------------------
`create_for_as`
```cpp
inline static ptr<allocator> create_for_as(const ptr<device> &device_ptr);
```
Creates an allocator specifically configured for acceleration structures.

**Parameters**:

- `device_ptr`: A smart pointer to the Vulkan device.

**Returns**:

- A smart pointer to the created `allocator`.

-----------------------------
### Destructor
```cpp
~allocator() override;
```
Cleans up the allocator and releases any associated Vulkan resources.

## Member Functions
`get_device_ptr`
```cpp
const ptr<device> &get_device_ptr() const final;
```
Returns a smart pointer to the Vulkan device associated with this allocator.

**Returns**:

- A constant smart pointer to the Vulkan device.

-----------------------------
`get_handle`
```cpp
VmaAllocator get_handle() const;
```
Returns the Vulkan memory allocator handle.
Returns:
- The VMA allocator handle.

-----------------------------

```cpp
#include "vkpp_allocator.hpp"

using vkpp;

void create_allocator(const ptr<device>& device) {
    VmaAllocatorCreateInfo create_info = {};
    create_info.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT; // Example flag

    ptr<allocator> my_allocator = allocator::create(device, create_info);
    if (!my_allocator) {
        // Handle allocation failure
        std::cerr << "Failed to create allocator!" << std::endl;
    } else {
        // Use my_allocator...
    }
}
```
