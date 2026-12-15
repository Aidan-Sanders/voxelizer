# Base Class

The `base` class in the VKPP library serves as a foundation for other classes that require shared pointer functionality. It utilizes `std::enable_shared_from_this` to provide a safe way for derived classes to obtain a shared pointer to themselves.

## Class Definition

```cpp
class base : public std::enable_shared_from_this<base>
```

## Member Functions
#### Protected Member Functions

`get_self_ptr` (Const Version)
```cpp
template <typename T>
inline ptr<const T> get_self_ptr() const;
```
Obtains a shared pointer to the derived class as a constant pointer.

**Template Parameters**:

- `T`: The type of the derived class.

**Returns**:

- A `ptr<const T>` pointing to the derived class.

-----------------------------

`get_self_ptr` (Non-Const Version)

```cpp
template <typename T>
inline ptr<T> get_self_ptr();
```
Obtains a shared pointer to the derived class.

**Template Parameters**:

- `T`: The type of the derived class.

**Returns**:

- A `ptr<T>` pointing to the derived class.

## Public Member Functions
### Constructor
```cpp
base();
```
The default constructor for the base class.

### Destructor
```cpp
virtual ~base() = default;
```
A virtual destructor for proper polymorphic behavior, ensuring that derived class destructors are called correctly.

### Deleted Member Functions
The following member functions are deleted to prevent copying and moving of `base` objects:

- **Copy Constructor**
```cpp
base(const base &) = delete;
```

- **Move Constructor**
```cpp
base(base &&) = delete;
```

- **Copy Assignment Operator**
```cpp
base &operator=(const base &) = delete;
```

- **Move Assignment Operator**
```cpp
base &operator=(base &&) = delete;
```



