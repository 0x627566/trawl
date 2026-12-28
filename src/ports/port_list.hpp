#pragma once

#include "net/protocol.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace trawl::ports {
  inline constexpr std::size_t ignored_state_max_ports = 25;
  enum class state : std::uint8_t {
    open,
    closed,
    filtered,
    open_or_filtered,
    timeout,
    error,
    unknown,
  };
  struct port_entry {
      port_entry(std::uint16_t number, net::protocol p) : port(number), protocol(p) {}
      std::uint16_t port{0};
      net::protocol protocol;
      state state_{state::unknown};
      std::chrono::nanoseconds elapsed{};
  };

  class port_list {
    public:
      port_list() = default;
      auto init(std::span<const std::uint16_t> p_list, net::protocol protocol) -> void {
        const auto idx = protocol_index(protocol);
        auto &list = ports[idx];
        list.clear();
        list.reserve(p_list.size());
        for (const std::uint16_t port : p_list) {
          list.emplace_back(port, protocol);
        }
        std::ranges::sort(list, {}, &port_entry::port);
        list.erase(std::unique(list.begin(), list.end(), [](const port_entry &a, const port_entry &b) { return a.port == b.port; }), list.end());
        state_counts_[idx][state_index(state::unknown)] = list.size();
      }
      auto set_port_state(std::uint16_t port, net::protocol protocol, state new_state, std::chrono::nanoseconds elapsed = {}) -> bool {
        auto &list = ports[protocol_index(protocol)];
        auto it = find_entry(list, port);
        if (it == list.end()) {
          return false;
        }

        --state_counts_[protocol_index(protocol)][state_index(it->state_)];
        ++state_counts_[protocol_index(protocol)][state_index(new_state)];
        it->state_ = new_state;
        it->elapsed = elapsed;
        return true;
      }

      [[nodiscard]] auto get_state_counts(state st) const -> std::size_t {
        return get_state_counts(net::protocol::tcp, st) + get_state_counts(net::protocol::udp, st);
      }

      [[nodiscard]] auto get_state_counts(net::protocol protocol, state st) const -> std::size_t {
        return state_counts_[protocol_index(protocol)][state_index(st)];
      }

      [[nodiscard]] auto num_ports() const -> std::size_t { return ports[0].size() + ports[1].size(); }

      [[nodiscard]] auto entries(net::protocol protocol) const -> std::span<const port_entry> { return ports[protocol_index(protocol)]; }

      [[nodiscard]] auto num_ignored_ports() const -> std::size_t {
        std::size_t total = 0;
        for (const auto st : {state::closed, state::filtered, state::open_or_filtered}) {
          if (is_ignored_state(st)) {
            total += get_state_counts(st);
          }
        }
        return total;
      }

      [[nodiscard]] auto is_ignored_state(state st) const -> bool {
        if (st == state::open || st == state::unknown || st == state::error) {
          return false;
        }
        return get_state_counts(st) > ignored_state_max_ports;
      }

    private:
      static constexpr std::size_t state_count = 7;

      static auto protocol_index(net::protocol protocol) -> std::size_t { return protocol == net::protocol::tcp ? 0 : 1; }

      static auto state_index(state st) -> std::size_t { return static_cast<std::size_t>(std::to_underlying(st)); }

      static auto find_entry(std::vector<port_entry> &list, std::uint16_t port) -> std::vector<port_entry>::iterator {
        return std::ranges::lower_bound(list, port, {}, &port_entry::port);
      }

      std::array<std::vector<port_entry>, net::max_supported_protocols> ports;
      std::array<std::array<std::size_t, state_count>, 2> state_counts_{};
  };

} // namespace trawl::ports
