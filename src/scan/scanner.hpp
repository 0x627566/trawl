#pragma once
#include "cli/options.hpp"
#include "ports/services.hpp"
#include "probe/prober.hpp"
#include "scan_list.hpp"
#include "target/target.hpp"
#include <asio/any_io_executor.hpp>
#include <asio/awaitable.hpp>
#include <chrono>
#include <cstdint>
#include <memory>
#include <queue>
#include <span>
#include <stop_token>
#include <vector>

namespace trawl::scan {

class scanner {
public:
  scanner(std::stop_token s, scan_list &s_l, ports::services &services);

  auto scan_batch(std::vector<std::unique_ptr<target::target>> &targets)
      -> asio::awaitable<void>;

  ~scanner();

private:
  std::stop_token stop;
  scan_list &s_list;
  options &opts;
  ports::services &services;
  int pending = 0;
  probe::prober prob{stop};
  std::chrono::microseconds timeout{std::chrono::seconds(5)};

  net::protocol current_protocol{net::protocol::tcp};
  std::span<const std::uint16_t> current_ports;

  struct target_progress {
      target::target *tgr = nullptr;
      std::size_t next_port_idx = 0;
  };
  std::vector<std::shared_ptr<target_progress>> target_states;

  auto init(std::vector<std::unique_ptr<target::target>> &targets,
            const std::vector<std::uint16_t> &port_specs,
            net::protocol protocol) -> asio::awaitable<void>;
  auto new_instance() -> probe::probe_instance;
  [[nodiscard]] auto has_fresh_ports() const noexcept -> bool;
  auto scan(probe::probe_instance pi) -> asio::awaitable<void>;
};

} // namespace trawl::scan
