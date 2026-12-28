#pragma once
#include <asio/ip/address.hpp>
#include <asio/ip/address_v4_iterator.hpp>
#include <asio/ip/address_v6_iterator.hpp>
#include <asio/ip/network_v4.hpp>
#include <asio/ip/network_v6.hpp>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace trawl::net {
  class net_block {
    public:
      explicit net_block(asio::ip::network_v4 net) : current_(net.hosts().begin()), end_(net.hosts().end()) {}
      explicit net_block(asio::ip::network_v6 net) : current_(net.hosts().begin()), end_(net.hosts().end()) {}
      [[nodiscard]] auto next() -> std::optional<asio::ip::address> {
        return std::visit(
            [this](auto &curr) -> std::optional<asio::ip::address> {
              using iter_t = std::remove_reference_t<decltype(curr)>;
              const auto &end = std::get<iter_t>(end_);
              if (curr == end) {
                return std::nullopt;
              }
              asio::ip::address addr(*curr);
              ++curr;
              return addr;
            },
            current_);
      }
      ~net_block() = default;

    private:
      using v4_iter = asio::ip::address_v4_iterator;
      using v6_iter = asio::ip::address_v6_iterator;
      std::variant<v4_iter, v6_iter> current_;
      std::variant<v4_iter, v6_iter> end_;
      std::string name_;
      std::vector<asio::ip::address> unscanned_;
  };

}
