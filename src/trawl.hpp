#pragma once

#include "cli/parse.hpp"
#include "config.hpp"
#include "ports/services.hpp"
#include "runtime/cancellation.hpp"
#include "runtime/signal_handler.hpp"
#include "scan/engine.hpp"
#include "scan/scan_list.hpp"
#include "target/target_source.hpp"
#include <asio/co_spawn.hpp>
#include <asio/io_context.hpp>
#include <memory>
#include <print>
#include <span>

namespace trawl {
  class trawl {
    public:
      trawl() = default;

      [[nodiscard]] auto start(int argc, char const *argv[]) -> int {
        cancellation_manager c_manager;
        signal_handler signal(ctx);
        signal.start([&](int) { c_manager.stop(); });

        std::span<char const *> args(argv + 1,
                                     static_cast<std::size_t>(argc - 1));
        if (auto err = cli::parse(args); !err) {
          std::println("{}", err.error());
          return 1;
        }

        p_loader = std::make_unique<ports::services>();
        if (auto err = p_loader->load(port_services); !err) {
          std::println("{}", err.error());
          return 1;
        }
        auto sl = scan::scan_list::build(p_loader.get());
        if (!sl) {
          std::println("{}", sl.error());
          return 1;
        }

        auto &opts = options::instance();
        t_source = std::make_unique<target::target_source>(c_manager.get_token());
        s_engin = std::make_unique<scan::engine>(c_manager.get_token(), t_source.get(), *sl, *p_loader);

        asio::co_spawn(ctx,
                       [&]() -> asio::awaitable<void> {
                         co_await t_source->init(opts.targets);
                         co_await s_engin->run();
                         signal.stop();
                         ctx.stop();
                       },
                       [](std::exception_ptr) {});

        ctx.run();
        return 0;
      }

      ~trawl() = default;

    private:
      asio::io_context ctx;
      std::unique_ptr<ports::services> p_loader;
      std::unique_ptr<target::target_source> t_source;
      std::unique_ptr<scan::engine> s_engin;
  };
} // namespace trawl
