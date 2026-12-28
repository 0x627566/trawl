#pragma once
#include "probe_instance.hpp"
#include <asio/awaitable.hpp>
#include <asio/as_tuple.hpp>
#include <asio/cancel_after.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/use_awaitable.hpp>
#include <chrono>
#include <cstdint>
#include <stop_token>

namespace trawl::probe {
  inline auto tcp(asio::ip::address addr, std::uint16_t port, std::stop_token stop,
                  std::chrono::microseconds time_out) -> asio::awaitable<result> {
    if (stop.stop_requested()) {
      co_return result{ports::state::timeout, std::chrono::nanoseconds::zero()};
    }

    auto executor = co_await asio::this_coro::executor;

    asio::ip::tcp::socket socket(executor);
    asio::ip::tcp::endpoint ep(addr, port);

    auto [ec] = co_await socket.async_connect(
        ep, asio::cancel_after(time_out, asio::as_tuple(asio::use_awaitable)));

    result r;
    if (ec == asio::error::operation_aborted || stop.stop_requested()) {
      r.status = ports::state::timeout;
    } else if (!ec) {
      r.status = ports::state::open;
    } else if (ec == asio::error::connection_refused ||
               ec == asio::error::connection_reset) {
      r.status = ports::state::closed;
    } else {
      r.status = ports::state::filtered;
    }
    co_return r;
  }
} // namespace trawl::probe
