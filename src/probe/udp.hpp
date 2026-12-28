#pragma once
#include "probe_instance.hpp"
#include <asio/awaitable.hpp>
#include <asio/as_tuple.hpp>
#include <asio/cancel_after.hpp>
#include <asio/ip/udp.hpp>
#include <asio/use_awaitable.hpp>
#include <array>
#include <chrono>
#include <cstdint>
#include <stop_token>

namespace trawl::probe {
  inline auto udp(asio::ip::address addr, std::uint16_t port, std::stop_token stop,
                  std::chrono::microseconds time_out) -> asio::awaitable<result> {
    if (stop.stop_requested()) {
      co_return result{ports::state::timeout, std::chrono::nanoseconds::zero()};
    }

    auto executor = co_await asio::this_coro::executor;

    asio::ip::udp::socket socket(executor);
    socket.open(asio::ip::udp::v4());
    asio::ip::udp::endpoint ep(addr, port);
    socket.connect(ep);

    // Send empty UDP probe
    std::array<std::uint8_t, 0> empty{};
    auto [send_ec, send_bytes] = co_await socket.async_send(
        asio::buffer(empty),
        asio::cancel_after(time_out, asio::as_tuple(asio::use_awaitable)));
    (void)send_bytes;

    if (send_ec == asio::error::operation_aborted || stop.stop_requested()) {
      co_return result{ports::state::timeout, std::chrono::nanoseconds::zero()};
    }

    // Wait for response or ICMP port unreachable
    std::array<std::uint8_t, 65536> recv_buf{};
    auto [recv_ec, bytes] = co_await socket.async_receive(
        asio::buffer(recv_buf),
        asio::cancel_after(time_out, asio::as_tuple(asio::use_awaitable)));

    result r;
    if (recv_ec == asio::error::operation_aborted || stop.stop_requested()) {
      r.status = ports::state::open_or_filtered;
    } else if (!recv_ec && bytes > 0) {
      r.status = ports::state::open;
    } else if (recv_ec == asio::error::connection_refused) {
      r.status = ports::state::closed;
    } else {
      r.status = ports::state::open_or_filtered;
    }
    co_return r;
  }
} // namespace trawl::probe
