#pragma once
#include "net/ip_parser.hpp"
#include "net/resolver.hpp"
#include "runtime/completion_guard.hpp"
#include "target.hpp"
#include "target_discovery.hpp"
#include <asio/awaitable.hpp>
#include <memory>
#include <optional>
#include <queue>
#include <span>
#include <stop_token>
#include <string>
#include <vector>
namespace trawl::target {
  class target_source {
    public:
      target_source(std::stop_token s) : stop(std::move(s)), discovery(stop) {  }
      [[nodiscard]] auto init(std::span<const std::string> targets) -> asio::awaitable<void> {
        auto executor = co_await asio::this_coro::executor;
        completion_guard guard(executor, 0);
        for (const auto &target : targets) {
          auto parsed = net::ip::parser(target);
          if (parsed) {
            blocks.push(parsed.value());
            continue;
          }
          guard.spawn(rsolve(target));
        }
        co_await guard.wait();
        co_return;
      }
      [[nodiscard]] auto empty() const -> bool { return blocks.empty(); }
      [[nodiscard]] auto next(std::size_t batch_size) -> asio::awaitable<std::optional<std::vector<std::unique_ptr<target>>>> {
        if (blocks.empty()) {
          co_return std::nullopt;
        }
        auto &block = blocks.front();
        std::vector<std::unique_ptr<target>> targets;
        targets.reserve(batch_size);
        while (!stop.stop_requested()) {
          if (targets.size() >= batch_size) {
            break;
          }
          auto address = block.next();
          if (!address) {
            blocks.pop();
            break;
          }
          auto t = std::make_unique<target>(std::move(*address));
          targets.push_back(std::move(t));
        }
        if (targets.empty()) {
          co_return std::nullopt;
        }

        co_await discovery.discover_batch(targets);
        co_return std::move(targets);
      }
      ~target_source() = default;

    private:
      std::stop_token stop;
      target_discovery discovery;
      std::queue<net::net_block> blocks;
      net::resolver resolver;
      auto rsolve(std::string host_name) -> asio::awaitable<void> {
        auto address = co_await resolver.resolve(host_name);
        if (address) {
          if (address->is_v4()) {
            blocks.emplace(asio::ip::make_network_v4(address->to_v4(), 32));
            co_return;
          }
          blocks.emplace(asio::ip::make_network_v6(address->to_v6(), 128));
          co_return;
        }
        co_return;
      }
  };

} // namespace trawl::target
