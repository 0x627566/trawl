#pragma once

#include "cli/options.hpp"
#include "ports/parser.hpp"
#include "ports/services.hpp"
#include "net/protocol.hpp"
#include <cstdint>
#include <cstdlib>
#include <print>
#include <utility>
#include <vector>
#include <expected>
namespace trawl::scan {
  struct scan_list {
      std::vector<std::uint16_t> tcp_ports;
      std::vector<std::uint16_t> udp_ports;

      [[nodiscard]] static auto build(ports::services *p_loader) -> std::expected<scan_list, std::string> {
        scan_list list;
        auto &opts = options::instance();

        std::vector<std::uint16_t> explicit_ports;
        if (!opts.port_spec.empty()) {
          auto parsed = ports::parse_ports(opts.port_spec);
          if (!parsed) {
            return std::unexpected(parsed.error());
          }
          explicit_ports = std::move(parsed.value());
        }

        auto select = [&](net::protocol proto) -> std::vector<std::uint16_t> {
          if (!explicit_ports.empty()) {
            return explicit_ports;
          }
          return p_loader->top(opts.top_ports, proto);
        };

        if (has(opts.s_flags, scan_flag::connect)) {
          list.tcp_ports = select(net::protocol::tcp);
        }
        if (has(opts.s_flags, scan_flag::udp)) {
          list.udp_ports = select(net::protocol::udp);
        }

        return list;
      }
  };

} // namespace trawl::scan
