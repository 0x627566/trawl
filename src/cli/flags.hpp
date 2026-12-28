#pragma once
#include <cstdint>
#include <utility>
namespace trawl {
  enum class scan_flag : std::uint32_t {
    connect = 1u << 1,
    udp = 1u << 2,
  };

  enum class ping_flag : std::uint32_t {
    icmp = 1u << 0,
    tcp = 1u << 1,
  };
  template <typename flag_type> [[nodiscard]] constexpr auto operator|(flag_type a, flag_type b) noexcept -> flag_type {
    return static_cast<flag_type>(std::to_underlying(a) | std::to_underlying(b));
  }

  template <typename flag_type> constexpr auto operator|=(flag_type &a, flag_type b) noexcept -> flag_type & {
    a = a | b;
    return a;
  }

  template <typename flag_type> [[nodiscard]] constexpr auto has(flag_type set, flag_type flag) noexcept -> bool {
    return (std::to_underlying(set) & std::to_underlying(flag)) != 0;
  }
}
