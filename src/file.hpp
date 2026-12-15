// File.hpp
#pragma once
#ifndef FILE_HPP
#define FILE_HPP 

#include <nfd.hpp>
#include <spdlog/spdlog.h>

namespace nfd = NFD;

// Selects a file using Native File Dialog with optional filters.
// Returns selected file path as std::optional<std::string>.
// Returns std::nullopt if user cancels or an error occurs.
std::optional<std::string> SelectFile(const nfdfilteritem_t filters[])
{
  nfd::Guard nfd_guard;
  nfd::UniquePath out_path;

  nfdresult_t result = nfd::OpenDialog(out_path, filters);

  if (result == NFD_OKAY) 
  {
    // Return selected file path
    return out_path.get(); 
  }
  else if (result == NFD_CANCEL) 
  {
    spdlog::debug("File selection cancelled by user.");
  }
  else 
  {
    spdlog::error("NFD error: {}", nfd::GetError());
  }
  return std::nullopt;
}

// Selects multiple files using Native File Dialog (NFD) with optional filters.
// Returns a vector of selected file paths wrapped in std::optional.
// Returns std::nullopt if the user cancels or an error occurs.
std::optional<std::vector<std::string>> SelectMultipleFiles(const nfdfilteritem_t filters[])
{
  std::vector<std::string> selected_files;
  nfd::Guard nfd_guard;                   
  nfd::UniquePathSet path_set;            

  nfdresult_t result = nfd::OpenDialogMultiple(path_set, filters);

  if (result == NFD_OKAY) 
  {
    nfdpathsetsize_t num_paths;
    nfd::PathSet::Count(path_set, num_paths);
    for (nfdpathsetsize_t i = 0; i < num_paths; ++i) {
      nfd::UniquePathSetPath path;
      nfd::PathSet::GetPath(path_set, i, path);

      selected_files.emplace_back(path.get());
      spdlog::debug("Selected file {}: {}", i, path.get());
    }

    // Return the vector of selected file paths
    return selected_files; 
  } 
  else if (result == NFD_CANCEL) 
  {
    spdlog::debug("User cancelled multi-file selection.");
  } 
  else 
  {
    spdlog::error("NFD error: {}", nfd::GetError());
  }

  return std::nullopt;
}

// Opens a Save File dialog using Native File Dialog (NFD) with optional filters.
// Allows specifying a default file name.
// Returns the chosen file path as std::optional<std::string>.
// Returns std::nullopt if user cancels or an error occurs.
std::optional<std::string> SaveFile(const std::string& default_name, const nfdfilteritem_t filters[])
{
  nfd::Guard nfd_guard;
  nfd::UniquePath save_path;

  // Open Save Dialog with optional filters and a default file name
  nfdresult_t result = nfd::SaveDialog(save_path, filters, 0, nullptr, default_name.c_str());

  if (result == NFD_OKAY) 
  {
    std::string path_str = save_path.get();
    spdlog::debug("Saved to: {}", path_str);
    return path_str;
  } 
  else if (result == NFD_CANCEL) 
  {
    spdlog::debug("User cancelled save selection.");
  } 
  else 
  {
    spdlog::error("NFD error: {}", nfd::GetError());
  }

  return std::nullopt;
}

#endif // FILE_HPP