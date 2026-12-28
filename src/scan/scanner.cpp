#include "scanner.hpp"
#include "cli/options.hpp"
#include "probe/prober.hpp"
#include "runtime/completion_guard.hpp"
#include <chrono>
#include <memory>
#include <span>

namespace trawl::scan {
  scanner::scanner(std::stop_token s, scan_list &s_l, ports::services &svc)
      : stop(std::move(s)), s_list(s_l), opts(options::instance()), services(svc) {}
  scanner::~scanner() = default;

  auto scanner::scan_batch(std::vector<std::unique_ptr<target::target>> &targets) -> asio::awaitable<void> {
    auto &opts = options::instance();
    if (has(opts.s_flags, scan_flag::connect)) {
      co_await init(targets, s_list.tcp_ports, net::protocol::tcp);
    }
    if (has(opts.s_flags, scan_flag::udp)) {
      co_await init(targets, s_list.udp_ports, net::protocol::udp);
    }
  }

  auto scanner::init(std::vector<std::unique_ptr<target::target>> &targets,
                     const std::vector<std::uint16_t> &port_specs,
                     net::protocol protocol) -> asio::awaitable<void> {
    target_states.clear();
    current_protocol = protocol;
    current_ports = port_specs;

    int total_pending = 0;
    for (auto &t : targets) {
      if (t && t->state == target::host_state::up) {
        auto tp = std::make_shared<target_progress>();
        tp->tgr = t.get();
        tp->next_port_idx = 0;
        target_states.push_back(tp);

        t->ports.init(port_specs, protocol);
        total_pending += static_cast<int>(port_specs.size());
      }
    }
    pending = total_pending;

    if (pending == 0) {
      co_return;
    }

    auto executor = co_await asio::this_coro::executor;
    completion_guard guard(executor, static_cast<std::size_t>(pending));

    // Spawn one worker per port×target — all ports scanned concurrently
    for (int i = 0; i < pending; ++i) {
      guard.spawn([this]() -> asio::awaitable<void> {
        auto pi = new_instance();
        if (pi.trg) {
          co_await scan(pi);
        }
      }());
    }

    co_await guard.wait();
  }

  auto scanner::new_instance() -> probe::probe_instance {
    if (current_ports.empty() || target_states.empty()) {
      return probe::probe_instance{};
    }

    const std::size_t n = target_states.size();
    static thread_local std::size_t scan_idx = 0;

    for (std::size_t i = 0; i < n; ++i) {
      const std::size_t idx = (scan_idx + i) % n;
      auto &sts = target_states[idx];

      if (!sts || !sts->tgr || sts->tgr->state != target::host_state::up || sts->next_port_idx >= current_ports.size()) {
        continue;
      }

      const auto portno = current_ports[sts->next_port_idx];
      sts->next_port_idx++;
      scan_idx = (idx + 1) % n;

      probe::probe_instance pi;
      pi.trg = sts->tgr;
      pi.port = portno;
      pi.protocol = current_protocol;
      return pi;
    }

    return probe::probe_instance{};
  }

  auto scanner::has_fresh_ports() const noexcept -> bool {
    if (current_ports.empty()) {
      return false;
    }
    for (const auto &sts : target_states) {
      if (sts && sts->tgr && sts->tgr->state == target::host_state::up && sts->next_port_idx < current_ports.size()) {
        return true;
      }
    }
    return false;
  }

  auto scanner::scan(probe::probe_instance pi) -> asio::awaitable<void> {
    if (!pi.trg || stop.stop_requested()) {
      co_return;
    }

    auto res = co_await prob.run(pi, timeout);
    if (res.status == ports::state::timeout) {
      res.status = ports::state::filtered;
    }
    pi.trg->ports.set_port_state(pi.port, pi.protocol, res.status, res.elapsed);
    if (pending > 0) {
      --pending;
    }
  }
} // namespace trawl::scan
