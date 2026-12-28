#pragma once
#include "probe_instance.hpp"
#include "tcp.hpp"
#include "udp.hpp"
#include <asio/awaitable.hpp>
#include <stop_token>

namespace trawl::probe {
  class prober {
    public:
      prober(std::stop_token s) : stop(std::move(s)) {}
      auto run(probe_instance pi, std::chrono::microseconds timeout)
          -> asio::awaitable<result> {
        switch (pi.protocol) {
        case net::protocol::tcp:
          co_return co_await tcp(pi.trg->address, pi.port, stop, timeout);
        case net::protocol::udp:
          co_return co_await udp(pi.trg->address, pi.port, stop, timeout);
        default:
          co_return result{};
        }
      }
      ~prober() = default;

    private:
      std::stop_token stop;
  };
} // namespace trawl::probe
