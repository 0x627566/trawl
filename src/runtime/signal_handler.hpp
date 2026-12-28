#pragma once
#include <asio/io_context.hpp>
#include <asio/signal_set.hpp>

#include <csignal>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace trawl {

  class signal_handler {
    public:
      explicit signal_handler(asio::io_context &ctx) : state_(std::make_shared<shared_state>(ctx)) {}

      signal_handler(const signal_handler &) = delete;
      auto operator=(const signal_handler &) -> signal_handler & = delete;

      ~signal_handler() { stop(); }

      auto start(std::move_only_function<void(int)> func) -> void {
        state_->funcs.push_back(std::move(func));
        arm();
      }

      auto stop() -> void {
        asio::error_code ec;
        state_->signals.cancel(ec);
        state_->funcs.clear();
      }

    private:
      struct shared_state {
          explicit shared_state(asio::io_context &ctx) : signals(ctx, SIGINT, SIGTERM) {}
          asio::signal_set signals;
          std::vector<std::move_only_function<void(int)>> funcs;
      };

      std::shared_ptr<shared_state> state_;

      auto arm() -> void {
        auto state = state_;
        state->signals.async_wait([state](const asio::error_code &ec, int sig) {
          if (ec) {
            return;
          }

          auto callbacks = std::move(state->funcs);
          state->funcs.clear();
          for (auto &func : callbacks) {
            if (func) {
              func(sig);
            }
          }

          asio::error_code ignored;
          state->signals.cancel(ignored);
        });
      }
  };

} // namespace trawl
