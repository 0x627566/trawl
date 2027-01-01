#pragma once
#include "options.hpp"
#include <print>
#include <string_view>

namespace trawl::cli {
  namespace {
    auto validate_ping_scan(options &opts) -> void {
      if (!opts.skip_discovery) {
        if (opts.p_flag == ping_flag{}) {
          if (opts.is_root)
            opts.p_flag = ping_flag::icmp | ping_flag::tcp;
          else
            opts.p_flag = ping_flag::tcp;
        } else {
          if (!opts.is_root) {
            bool icmp_flag = has(opts.p_flag, ping_flag::icmp);
            if (icmp_flag) {
              std::println("warning: No root privileges; using TCP instead of ICMP for ping scan.");
              opts.p_flag = ping_flag::tcp;
            }
          }
        }
      }
      // Fill default TCP discovery ports if empty
      if (has(opts.p_flag, ping_flag::tcp) && opts.discover_tcp_ports.empty()) {
        opts.discover_tcp_ports = {80, 443, 22};
      }
    }

    auto validate_port_scan(options &opts) -> void {
      if (opts.s_flags == scan_flag{}) {
        opts.s_flags = scan_flag::connect;
      }
    }
  } // namespace

  inline auto finalize() -> void {
    auto &opts = options::instance();
    validate_ping_scan(opts);
    validate_port_scan(opts);
  }
} // namespace trawl::cli