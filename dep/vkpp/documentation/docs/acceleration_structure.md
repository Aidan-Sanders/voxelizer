# Acceleration Structure Class

The `acceleration_structure` class in the VKPP library is responsible for managing Vulkan acceleration structures, which are used for ray tracing in graphics applications.

## Class Definition

```cpp
class acceleration_structure final : public device_object_base 
```

## Member Variables

- `ptr<buffer_base> m_buffer`: A smart pointer to the buffer that stores the acceleration structure.

- `VkAccelerationStructureKHR m_accel_struct`: The Vulkan handle for the acceleration structure.

- `VkDeviceAddress m_device_address`: The device address of the acceleration structure.

- `VkDeviceSize m_offset`: The offset within the buffer where the acceleration structure is located.

- `VkDeviceSize m_size`: The size of the acceleration structure.

## Public Member Functions
#### Static Functions
`create`
```cpp
static ptr<acceleration_structure> create(
    const ptr<buffer_base>& buffer,
    VkAccelerationStructureCreateInfoKHR create_info);
```
Creates an acceleration structure using the provided buffer and create info.

**Parameters:**

- `buffer`: A smart pointer to the buffer that will hold the acceleration structure.

- `create_info`: A struct containing parameters for creating the acceleration structure.

**Returns**: A smart pointer to the created acceleration_structure.

-----------------------------

`create`
```cpp
static ptr<acceleration_structure> create(
    const ptr<device> &device, 
    VkDeviceSize size,
    VkAccelerationStructureTypeKHR type,
    const std::vector<ptr<queue>> &access_queues = {});
```
Creates an acceleration structure with a specified size and type.

**Parameters**:

- `device`: A smart pointer to the Vulkan device.

- `size`: The size of the acceleration structure.

- `type`: The type of the acceleration structure.

- `access_queues`: A vector of smart pointers to queues that will access the acceleration structure.

**Returns**: A smart pointer to the created acceleration_structure.

-----------------------------

#### Destructor
```cpp
~acceleration_structure() final;
```
Cleans up the acceleration structure, releasing any Vulkan resources.

## Member Functions

`get_device_ptr`
```cpp
inline const ptr<device>& get_device_ptr() const;
```
Returns a smart pointer to the Vulkan device associated with the acceleration structure.

-----------------------------

`get_buffer`

```cpp
inline const ptr<buffer_base>& get_buffer() const;
```
Returns a smart pointer to the buffer that holds the acceleration structure.

-----------------------------

`get_device_address`
```cpp
inline VkDeviceAddress get_device_address() const;
```
Returns the device address of the acceleration structure.

-----------------------------
`get_handle`
```cpp
inline const VkAccelerationStructureKHR& get_handle() const;
```
Returns the Vulkan handle of the acceleration structure.

-----------------------------
`get_offset`
```cpp
inline VkDeviceSize get_offset() const;
```
Returns the offset of the acceleration structure within the buffer.

-----------------------------
`get_size`
```cpp
inline VkDeviceSize get_size() const;
```
Returns the size of the acceleration structure.