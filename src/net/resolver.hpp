#pragma once
#include "cli/options.hpp"
#include "runtime/stop_cancellation.hpp"
#include <asio/awaitable.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/redirect_error.hpp>
#include <asio/this_coro.hpp>
#include <asio/use_awaitable.hpp>
#include <optional>
#include <stop_token>
namespace trawl::net {
  class resolver {
    public:
      resolver() = default;
      [[nodiscard]] auto resolve(std::string_view host_name) -> asio::awaitable<std::optional<asio::ip::address>> {
        auto executor = co_await asio::this_coro::executor;
        asio::ip::tcp::resolver r(executor);
        stop_cancellation sc(token);
        asio::error_code ec;
        auto end_points =
            co_await r.async_resolve(std::string(host_name), "", sc.bind(asio::redirect_error(asio::use_awaitable, ec)));
        if (end_points.empty()) {
          co_return std::nullopt;
        }
        if (end_points.size() > 1) {
          asio::ip::address addr;
          int address_family = options::instance().address_family;
          for (const auto &end_point : end_points) {
            addr = end_point.endpoint().address();
            if (addr.is_v4() && address_family == AF_INET) {
              break;
            } else if (addr.is_v6() && address_family == AF_INET6) {
              break;
            }
          }

          std::println("Warning: Hostname {} resolves to {} IPs. Using {}.", host_name, end_points.size(), addr.to_string());
          co_return addr;
        }
        co_return end_points.begin()->endpoint().address();
      }
      ~resolver() = default;

    private:
      std::stop_token token;
  };
} // namespace trawl::net
