#pragma once
#include "ports/services.hpp"
#include "target/target.hpp"
#include <chrono>
#include <string>
#include <string_view>

namespace trawl::scan::output {

  [[nodiscard]] inline auto state_str(ports::state st) -> std::string_view {
    switch (st) {
    case ports::state::open:
      return "open";
    case ports::state::closed:
      return "closed";
    case ports::state::filtered:
      return "filtered";
    case ports::state::open_or_filtered:
      return "open|filtered";
    case ports::state::timeout:
      return "timeout";
    case ports::state::error:
      return "error";
    case ports::state::unknown:
      return "unknown";
    }
    return "unknown";
  }

  inline auto print_target(const target::target &t, const ports::services &services) -> void {
    auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        t.scan_finished - t.scan_started);
    double elapsed_ms = static_cast<double>(elapsed.count()) / 1'000.0;

    int open_count = 0;
    int closed_count = 0;
    for (net::protocol proto : {net::protocol::tcp, net::protocol::udp}) {
      auto entries = t.ports.entries(proto);
      for (const auto &entry : entries) {
        if (entry.state_ == ports::state::open) {
          ++open_count;
        } else if (entry.state_ == ports::state::closed ||
                   entry.state_ == ports::state::filtered ||
                   entry.state_ == ports::state::timeout ||
                   entry.state_ == ports::state::error) {
          ++closed_count;
        }
      }
    }

    std::println("{} ({}) [{} · {:.2f}ms · {} open / {} closed]",
                 (t.host_name.empty() ? t.address.to_string() : t.host_name),
                 t.address.to_string(),
                 t.state == target::host_state::up ? "up" : "down",
                 elapsed_ms,
                 open_count,
                 closed_count);

    for (net::protocol proto : {net::protocol::tcp, net::protocol::udp}) {
      auto entries = t.ports.entries(proto);
      for (const auto &entry : entries) {
        if (entry.state_ == ports::state::open) {
          auto svc = services.get_service(proto, entry.port);
          std::println("    {}/{}    [{}]     {}", entry.port,
                       proto == net::protocol::tcp ? "tcp" : "udp",
                       state_str(entry.state_),
                       svc ? *svc : "");
        }
      }
    }

    // Count non-open ports (closed + filtered + timeout + error)
    int non_open_count = 0;
    for (net::protocol proto : {net::protocol::tcp, net::protocol::udp}) {
      auto entries = t.ports.entries(proto);
      for (const auto &entry : entries) {
        if (entry.state_ != ports::state::open) {
          ++non_open_count;
        }
      }
    }

    if (non_open_count > 25) {
      for (net::protocol proto : {net::protocol::tcp, net::protocol::udp}) {
        int proto_non_open = 0;
        auto entries = t.ports.entries(proto);
        for (const auto &entry : entries) {
          if (entry.state_ != ports::state::open) {
            ++proto_non_open;
          }
        }
        if (proto_non_open > 0) {
          std::println("    *         [closed]   {} {} ports (conn-refused)", proto_non_open,
                       proto == net::protocol::tcp ? "tcp" : "udp");
        }
      }
    } else {
      for (net::protocol proto : {net::protocol::tcp, net::protocol::udp}) {
        auto entries = t.ports.entries(proto);
        for (const auto &entry : entries) {
          if (entry.state_ != ports::state::open) {
            auto svc = services.get_service(proto, entry.port);
            std::println("    {}/{}    [{}]     {}", entry.port,
                         proto == net::protocol::tcp ? "tcp" : "udp",
                         state_str(entry.state_),
                         svc ? *svc : "");
          }
        }
      }
    }

    std::println();
  }

} // namespace trawl::scan::output
