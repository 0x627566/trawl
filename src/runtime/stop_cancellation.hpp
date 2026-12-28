#pragma once

#include <asio/bind_cancellation_slot.hpp>
#include <asio/cancellation_signal.hpp>
#include <asio/cancellation_type.hpp>
#include <stop_token>
#include <utility>

namespace trawl {
  struct stop_cancellation {
      struct on_stop {
          asio::cancellation_signal *sig;
          asio::cancellation_type type;

          auto operator()() const noexcept -> void { sig->emit(type); }
      };

      asio::cancellation_signal sig;
      std::stop_callback<on_stop> cb;

      explicit stop_cancellation(std::stop_token st, asio::cancellation_type type = asio::cancellation_type::terminal)
          : cb(std::move(st), on_stop{&sig, type}) {}

      stop_cancellation(const stop_cancellation &) = delete;
      auto operator=(const stop_cancellation &) -> stop_cancellation & = delete;
      stop_cancellation(stop_cancellation &&) = delete;
      auto operator=(stop_cancellation &&) -> stop_cancellation & = delete;

      template <typename CompletionToken> auto bind(CompletionToken &&token) {
        return asio::bind_cancellation_slot(sig.slot(), std::forward<CompletionToken>(token));
      }
  };
} // namespace trawl
