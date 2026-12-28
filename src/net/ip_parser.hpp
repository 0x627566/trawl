#pragma once
#include "net_block.hpp"
#include <expected>
#include <string_view>
namespace trawl::net::ip {
  [[nodiscard]] inline auto parser(std::string_view spec) -> std::optional<net_block> {
    asio::error_code ec;
    if (spec.contains(':')) {
      if (spec.contains('/')) {
        if (auto net = asio::ip::make_network_v6(spec, ec); !ec) {
          return net_block(net);
        }
      } else {
        if (auto addr = asio::ip::make_address_v6(spec, ec); !ec) {
          return net_block(asio::ip::make_network_v6(addr, 128));
        }
      }
    }
    if (spec.contains('/')) {
      if (auto net = asio::ip::make_network_v4(spec, ec); !ec) {
        return net_block(net);
      }
    } else {
      if (auto addr = asio::ip::make_address_v4(spec, ec); !ec) {
        return net_block(asio::ip::make_network_v4(addr, 32));
      }
    }
    return std::nullopt;
  }
}
