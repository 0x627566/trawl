#pragma once
#include "help.hpp"
#include "options.hpp"
#include <expected>
#include <format>
#include <span>
#include <string>
namespace trawl::cli {
  [[nodiscard]] inline auto extract_next_arg(std::size_t &index, std::span<char const *> args, std::string_view flag_name)
      -> std::expected<std::string, std::string>;
  [[nodiscard]] inline auto parse(std::span<char const *> args) -> std::expected<void, std::string> {
    auto &opts = options::instance();
    if (args.empty()) {
      print_help();
      exit(1);
    }
    for (std::size_t index = 0; index < args.size(); ++index) {
      std::string arg = args[index];
      if (arg == "-h" || arg == "--help") {
        print_help();
        exit(1);
      }
      if (arg == "-p" || arg == "--port") {
        if (auto val = extract_next_arg(index, args, arg); val) {
          opts.port_spec = *val;
        } else {
          return std::unexpected(val.error());
        }
      } else if (arg == "--top-ports") {
        if (auto val = extract_next_arg(index, args, arg); val) {
          try {
            opts.top_ports = std::stoull(*val);
          } catch (...) {
            return std::unexpected(std::format("invalid value for --top-ports: {}", *val));
          }
        } else {
          return std::unexpected(val.error());
        }
      } else if (arg.starts_with("--top-ports=")) {
        auto val = arg.substr(std::string("--top-ports=").size());
        try {
          opts.top_ports = std::stoull(val);
        } catch (...) {
          return std::unexpected(std::format("invalid value for --top-ports: {}", val));
        }
      } else if (arg == "-sT") {
        opts.s_flags |= scan_flag::connect;
      } else if (arg == "-sU") {
        opts.s_flags |= scan_flag::udp;
      } else if (!arg.empty() && arg[0] != '-') {
        opts.targets.push_back(arg);
      }
    }
    return {};
  }
  [[nodiscard]] inline auto extract_next_arg(std::size_t &index, std::span<char const *> args, std::string_view flag_name)
      -> std::expected<std::string, std::string> {
    if (index + 1 >= args.size()) {
      return std::unexpected(std::format("missing value after {}", flag_name));
    }
    std::string next_val{args[++index]};
    if (next_val.empty() || next_val.starts_with('-')) {
      return std::unexpected(std::format("invalid or missing value after {}", flag_name));
    }
    return next_val;
  }

} // namespace trawl::cli
