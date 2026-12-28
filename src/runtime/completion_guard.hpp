#pragma once
#include <asio/any_io_executor.hpp>
#include <asio/as_tuple.hpp>
#include <asio/awaitable.hpp>
#include <asio/co_spawn.hpp>
#include <asio/steady_timer.hpp>
#include <asio/use_awaitable.hpp>
#include <cstddef>
#include <exception>
#include <memory>
#include <utility>

namespace trawl {
  class completion_guard {
    public:
      completion_guard(asio::any_io_executor ex, std::size_t count)
          : state_(std::make_shared<shared_state>(std::move(ex), count)) {}

      completion_guard(const completion_guard &) = delete;
      auto operator=(const completion_guard &) -> completion_guard & = delete;

      auto spawn(asio::awaitable<void> task) -> void {
        auto state = state_;
        if (state->budget > 0) {
          --state->budget;
        }
        ++state->outstanding;
        asio::co_spawn(
            state->executor, std::move(task), [state](std::exception_ptr ep) {
              if (ep && !state->first_exception) {
                state->first_exception = std::move(ep);
              }
              if (state->outstanding > 0 && --state->outstanding == 0) {
                state->done.cancel();
              }
            });
      }

      auto wait() -> asio::awaitable<void> {
        auto state = state_;
        while (state->outstanding > 0) {
          state->done.expires_at(asio::steady_timer::time_point::max());
          co_await state->done.async_wait(asio::as_tuple(asio::use_awaitable));
        }
      }

    private:
      struct shared_state {
          shared_state(asio::any_io_executor ex, std::size_t count)
              : executor(std::move(ex)), budget(count), done(executor, asio::steady_timer::time_point::max()) {}

          asio::any_io_executor executor;
          std::size_t budget;
          std::size_t outstanding{0};
          std::exception_ptr first_exception;
          asio::steady_timer done;
      };

      std::shared_ptr<shared_state> state_;
  };

} // namespace trawl
