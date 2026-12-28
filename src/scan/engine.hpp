#pragma once
#include "scan_list.hpp"
#include "scanner.hpp"
#include "target/target_source.hpp"
#include "scan/output.hpp"
#include "ports/services.hpp"
#include <asio/awaitable.hpp>
#include <stop_token>
namespace trawl::scan {
  class engine {
    public:
      engine(std::stop_token s, target::target_source *t_s, scan_list &s_l, ports::services &svc)
          : stop(std::move(s)), t_group(t_s), ports(s_l), services(svc) {
        sc = std::make_unique<scanner>(stop, s_l, services);
      }
      ~engine() = default;
      auto run() -> asio::awaitable<void> {
        std::size_t group_size = determine_group_size();
        while (!stop.stop_requested()) {
          auto next_batch = co_await t_group->next(group_size);
          if (!next_batch) {
            break;
          }
          co_await sc->scan_batch(*next_batch);
          for (auto &t : *next_batch) {
            output::print_target(*t, services);
          }
        }
      }

    private:
      std::stop_token stop;
      target::target_source *t_group;
      std::unique_ptr<scanner> sc;
      scan_list &ports;
      ports::services &services;
      [[nodiscard]] auto determine_group_size() const -> std::size_t { return 128; }
  };

} // namespace trawl::scan
