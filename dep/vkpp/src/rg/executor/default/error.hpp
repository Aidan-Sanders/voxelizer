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

#pragma once

#ifndef VKPP_RG_DEF_EXE_ERROR_HPP
#define VKPP_RG_DEF_EXE_ERROR_HPP

#include <vkpp_rg/interface/alias.hpp>
#include <vkpp_rg/interface/key.hpp>
#include <stdexcept>
#include <variant>

namespace vkpp_rg_executor 
{

using namespace vkpp_rg::interface;

namespace error 
{

struct null_resource_t 
{
  global_key parent;
  inline std::string format() const 
  { 
    return "Null Resource in " + parent.format(); 
  }
};

struct null_input_t 
{
  global_key parent;
  inline std::string format() const 
  { 
    return "Null Input in " + parent.format(); 
  }
};

struct null_pass_t 
{
  global_key parent;
  inline std::string format() const 
  { 
    return "Null Pass in " + parent.format(); 
  }
};

struct resource_not_found_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Resource " + key.format() + " not found"; 
  }
};

struct input_not_found_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Input " + key.format() + " not found"; 
  }
};

struct pass_not_found_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Pass " + key.format() + " not found"; 
  }
};

struct alias_no_match_t 
{
  alias_base alias;
  resource_type actual_type;
  inline std::string format() const 
  {
    return "Alias source " + alias.get_source_key().format() 
         + " is not matched with type " + std::to_string(
           static_cast<int>(actual_type));
  }
};

struct write_to_last_frame_t 
{
  alias_base alias;
  inline std::string format() const 
  { 
    return "Write to last frame source " + alias.get_source_key().format();
  }
};

struct lf_resource_src_unused_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Last frame resource " + key.format() + " has unused source resource"; 
  }
};

struct multiple_write_t 
{
  alias_base alias;
  inline std::string format() const 
  {
    return "Alias source " + alias.get_source_key().format() 
         + " is written multiple times";
  }
};

struct resource_multi_input_t 
{
  alias_base alias;
  inline std::string format() const 
  {
    return "Alias source " + alias.get_source_key().format() 
         + " is input multiple times in the same pass";
  }
};

struct pass_not_dag_t 
{
  inline std::string format() const 
  { 
    return "Pass cycle dependencies in Render Graph"; 
  }
};

struct resource_not_tree 
{
  inline std::string format() const 
  { 
    return "Resources are not tree structured"; 
  }
};

struct resource_lf_parent 
{
  global_key key;
  inline std::string format() const 
  {
    return "Last frame resource " + key.format() 
         + " is referenced by another resource";
  }
};

struct resource_ext_parent_t 
{
  global_key key;
  inline std::string format() const 
  {
    return "External resource " + key.format() 
         + " is referenced by another resource";
  }
};

struct image_not_merge_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Image " + key.format() + " failed to merge"; 
  }
};

struct buffer_not_merge_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Buffer " + key.format() + " failed to merge"; 
  }
};

struct dup_attachment_index_t
{
  global_key key;
  inline std::string format() const 
  { 
    return "Duplicated attachment index with " + key.format(); 
  }
};

struct dup_descriptor_index_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Duplicated descriptor index with " + key.format(); 
  }
};

struct invalid_descriptor_array_t 
{
  global_key key;
  inline std::string format() const 
  { 
    return "Invalid descriptor array in Pass " + key.format(); 
  }
};

struct resource_last_input_not_root 
{
  global_key key;
  inline std::string format() const 
  {
    return "Last inputs for resource " + key.format() 
         + " is not on its root resource";
  }
};

template <typename _error> 
struct exception_t : public std::exception 
{
  std::string format;
  explicit exception_t(_error error) : format{error.format()} {}
  inline const char *what() const noexcept override { return format.c_str(); }
};

template <typename _error> 
void throw_error(_error &&error) 
{
  throw exception_t<_error>{std::forward<_error>(error)};
  // TODO: abort() if exception is disabled
}

} // namespace error

} // namespace vkpp_rg_executor

#endif // VKPP_RG_DEF_EXE_ERROR_HPP 