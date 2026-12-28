#pragma once

#include <charconv>
#include <cstdint>
#include <expected>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace trawl::ports {
  namespace detail {
    [[nodiscard]] inline auto trim_port_spec(std::string_view spec) -> std::string_view {
      std::size_t begin = 0;
      std::size_t end = spec.size();
      while (begin < end && (spec[begin] == ' ' || spec[begin] == '\t')) {
        ++begin;
      }
      while (end > begin && (spec[end - 1] == ' ' || spec[end - 1] == '\t')) {
        --end;
      }
      return std::string_view{spec.data() + begin, end - begin};
    }
  }

  [[nodiscard]] inline auto parse_ports(std::string_view spec)
      -> std::expected<std::vector<std::uint16_t>, std::string> {
    std::vector<std::uint16_t> ports;
    if (spec.empty()) {
      return std::unexpected("empty port specification");
    }
    for (auto part : spec | std::views::split(',')) {
      std::string_view port(part);
      port = detail::trim_port_spec(port);
      if (port.empty()) {
        return std::unexpected("empty port in port specification");
      }
      std::uint32_t range_start = 0;
      std::uint32_t range_end = 0;
      const auto dash = port.find('-');
      if (dash != std::string_view::npos) {
        const std::string_view start_spec = detail::trim_port_spec(port.substr(0, dash));
        const std::string_view end_spec = detail::trim_port_spec(port.substr(dash + 1));
        if (start_spec.empty() || end_spec.empty()) {
          return std::unexpected(std::format("invalid port range: {}", port));
        }
        std::uint32_t start_value = 0;
        std::uint32_t end_value = 0;
        const char *const start_end = start_spec.data() + start_spec.size();
        const auto [start_ptr, start_ec] = std::from_chars(start_spec.data(), start_end, start_value);
        const char *const end_end = end_spec.data() + end_spec.size();
        const auto [end_ptr, end_ec] = std::from_chars(end_spec.data(), end_end, end_value);
        if (start_ec != std::errc() || start_ptr != start_end || end_ec != std::errc() || end_ptr != end_end) {
          return std::unexpected("ports specified must be between 1 and 65535 inclusive");
        }
        if (start_value < 1 || end_value > 65535 || start_value > end_value) {
          return std::unexpected(std::format("invalid port range: {}", port));
        }
        range_start = start_value;
        range_end = end_value;
      } else {
        std::uint16_t port_value = 0;
        const char *const end = port.data() + port.size();
        const auto [ptr, ec] = std::from_chars(port.data(), end, port_value);
        if (ec != std::errc() || ptr != end) {
          return std::unexpected("ports specified must be between 1 and 65535 inclusive");
        }
        if (port_value < 1) {
          return std::unexpected("ports specified must be between 1 and 65535 inclusive");
        }
        range_start = port_value;
        range_end = port_value;
      }
      for (std::uint32_t p = range_start; p <= range_end; ++p) {
        ports.push_back(static_cast<std::uint16_t>(p));
      }
    }
    return ports;
  }

} // namespace trawl::ports
