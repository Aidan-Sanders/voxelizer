/*
 * Copyright (c) 2025 REFUGE STUDIOS PTY LTD. All rights reserved.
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
#ifndef APP_INFO_HPP 
#define APP_INFO_HPP 

#include <string_view>

namespace app_info {

static constexpr std::string_view NAME        = "USSVDAG Viewer";
static constexpr std::string_view VERSION     = "1.0.0";
static constexpr std::string_view COPYRIGHT   = "Copyright (c) 2025 REFUGE STUDIOS PTY LTD";
static constexpr std::string_view LICENSE     = "All rights reserved.";
static constexpr std::string_view WEBSITE     = "https://refugestudios.com.au";
static constexpr std::string_view BUILD_DATE  = __DATE__;
static constexpr std::string_view BUILD_TIME  = __TIME__;

void print()
{
  constexpr std::string_view line = "--------------------------------------------------";
  std::cout << line << "\n";
  std::cout << NAME << "\n";
  std::cout << COPYRIGHT << "\n";
  std::cout << LICENSE << "\n";
  std::cout << "Version: " << VERSION << "\n";
  std::cout << "Built on: " << BUILD_DATE << " at " << BUILD_TIME << "\n";
  std::cout << "Website: " << WEBSITE << "\n";
  std::cout << line << "\n";
}

void print_usage(const char* prog_name)
{
  std::cout << "Usage: " << prog_name << " <filename> [options]\n\n"
            << "Options:\n"
            << "  --width <int>         Set viewport width (default: 800)\n"
            << "  --height <int>        Set viewport height (default: 600)\n"
            << "  --force-opengl        Force OpenGL rendering backend\n"
            << "  --version             Print version and exit\n"
            << "  --help                Show this help message\n";
}

void print_version()
{
  std::cout << NAME << " v" << VERSION << " (built " << BUILD_DATE << " " << BUILD_TIME << ")\n";
}

}// namespace app_info

// Application configuration
struct app_config_t 
{
  int width = 800;
  int height = 600;
  bool force_opengl = false;
  std::string filename;
};

// Parses arguments into an AppConfig, returns false on error
bool parse_arguments(int argc, char** argv, app_config_t& config)
{
  for (int i = 1; i < argc; ++i)
  {
    const char* arg = argv[i];

    if (std::strcmp(arg, "--width") == 0 && i + 1 < argc)
      config.width = std::atoi(argv[++i]);

    else if (std::strcmp(arg, "--height") == 0 && i + 1 < argc)
      config.height = std::atoi(argv[++i]);

    else if (std::strcmp(arg, "--force-opengl") == 0)
      config.force_opengl = true;

    else if (std::strcmp(arg, "--help") == 0)
    {
      app_info::print_usage(argv[0]);
      return false;
    }
    else if (std::strcmp(arg, "--version") == 0)
    {
      app_info::print_version();
      return false;
    }
    else if (arg[0] != '-' && config.filename.empty())
      config.filename = arg;

    else
    {
      std::cerr << "Unknown or malformed argument: " << arg << "\n";
      app_info::print_usage(argv[0]);
      return false;
    }
  }

  if (config.filename.empty())
  {
    std::cerr << "Error: No input file provided.\n";
    app_info::print_usage(argv[0]);
    return false;
  }

  return true;
}

#endif // APP_INFO_HPP