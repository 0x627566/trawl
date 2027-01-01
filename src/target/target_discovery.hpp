#pragma once

#include "cli/options.hpp"
#include "net/protocol.hpp"
#include "probe/prober.hpp"
#include "runtime/completion_guard.hpp"
#include "target.hpp"

#include <asio/awaitable.hpp>
#include <chrono>
#include <cstdint>
#include <print>
#include <span>
#include <stop_token>

namespace trawl::target {
  class target_discovery {
    public:
      target_discovery(std::stop_token s) : stop(std::move(s)), prob(stop), opts(options::instance()) {}
      ~target_discovery() = default;

      auto discover_batch(std::span<std::unique_ptr<target>> targets) -> asio::awaitable<void> {
        if (opts.skip_discovery) {
          for (auto &t : targets) {
            t->state = host_state::up;
          }
          co_return;
        }

        auto executor = co_await asio::this_coro::executor;
        completion_guard guard(executor, targets.size());
        for (auto &t : targets) {
          guard.spawn(discover(t.get()));
        }
        co_await guard.wait();
      }

    private:
      std::stop_token stop;
      probe::prober prob;
      options &opts;

      auto discover(target *t) -> asio::awaitable<void> {
        probe::probe_instance pi;
        pi.trg = t;

        if (has(opts.p_flag, ping_flag::icmp)) {
          std::println("warning: ICMP host discovery not yet implemented; using TCP discovery instead.");
        }

        if (has(opts.p_flag, ping_flag::tcp)) {
          pi.protocol = net::protocol::tcp;
          for (std::uint16_t port : opts.discover_tcp_ports) {
            pi.port = port;
            auto result = co_await prob.run(pi, std::chrono::seconds(2));
            if (result.status == ports::state::open) {
              t->state = host_state::up;
              co_return;
            }
          }
        }

        t->state = host_state::down;
      }
  };

} // namespace trawl::target
