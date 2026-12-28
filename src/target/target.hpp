#pragma once
#include "ports/port_list.hpp"
#include <asio/ip/address.hpp>
#include <chrono>
#include <string>
namespace trawl::target {
  enum class host_state : std::uint8_t {
    unknown,
    up,
    down,
  };
  struct target {
      target(asio::ip::address addr) : address(std::move(addr)) {}
      std::string host_name;
      asio::ip::address address;
      ports::port_list ports;
      host_state state{host_state::up};
      std::chrono::steady_clock::time_point scan_started{};
      std::chrono::steady_clock::time_point scan_finished{};
  };

} // namespace trawl::target
