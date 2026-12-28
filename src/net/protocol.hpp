#pragma once

#include <cstdint>

namespace trawl::net {
  enum class protocol : std::uint8_t {
    tcp = 6,
    udp = 17,
  };
  inline constexpr std::size_t max_supported_protocols = 2;
} // namespace trawl::net
