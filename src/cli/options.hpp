#pragma once

#include "flags.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <sys/socket.h>
#include <vector>
namespace trawl {
  struct options {
      bool is_root{false};
      bool skip_discovery{false};
      int address_family{AF_INET};
      scan_flag s_flags{};
      ping_flag p_flag{};
      std::vector<std::uint16_t> discover_tcp_ports{};
      std::size_t max_attempts{5};
      std::size_t top_ports{1000};
      std::string port_spec;
      std::vector<std::string> targets;

      [[nodiscard]] static auto instance() -> options & {
        static options opts;
        return opts;
      }
  };

} // namespace trawl
