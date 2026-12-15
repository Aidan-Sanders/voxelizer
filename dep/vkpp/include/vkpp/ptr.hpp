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

#ifndef VKPP_PTR_HPP
#define VKPP_PTR_HPP

#include <memory>
#include <type_traits>
#include <cstdint>

namespace vkpp {

// Alias for shared_ptr
template <typename T> using ptr = std::shared_ptr<T>;

// Alias for unique_ptr
template <typename T> using uptr = std::unique_ptr<T>;

// Helper for creating shared_ptr
template <typename T, typename... Args>
inline std::enable_if_t<!std::is_array_v<T>, ptr<T>> make_ptr(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) 
{
	return std::make_shared<T>(std::forward<Args>(args)...);
}

// Helper for creating unique_ptr
template <typename T, typename... Args>
inline std::enable_if_t<!std::is_array_v<T>, uptr<T>> make_uptr(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) 
{
	return std::make_unique<T>(std::forward<Args>(args)...);
}

} // namespace vkpp

#endif // VKPP_PTR_HPP
