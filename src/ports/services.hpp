#pragma once

#include "net/protocol.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <flat_map>
#include <glaze/glaze.hpp>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace trawl::ports {
  using net::protocol;
  class services {
    public:
      struct port_services {
          std::string name;
          std::uint16_t port = 0;
          double prominence = 0.0;
          std::optional<std::string> description;
      };

      services() = default;
      ~services() = default;

      [[nodiscard]] auto load(std::string_view services_path) -> std::expected<void, std::string> {
        struct raw_port_services {
            std::string name;
            std::uint16_t port = 0;
            std::optional<std::string> protocol;
            double prominence = 0.0;
            std::optional<std::string> description;
        };
        struct services_file {
            std::vector<raw_port_services> records;
        };

        services_file doc;
        if (auto err =
                glz::read_file_json<glz::opts{.error_on_unknown_keys = false}>(doc, services_path, std::string{});
            err) {
          return std::unexpected("failed to load port services from " + std::string(services_path));
        }

        std::array<std::vector<port_services>, protocol_count> grouped;
        for (raw_port_services &entry : doc.records) {
          std::optional<protocol> proto;
          if (entry.protocol == "tcp") {
            proto = protocol::tcp;
          } else if (entry.protocol == "udp") {
            proto = protocol::udp;
          }
          if (!proto) {
            continue;
          }

          grouped[protocol_index(*proto)].push_back(port_services{
              .name = std::move(entry.name),
              .port = entry.port,
              .prominence = entry.prominence,
              .description = std::move(entry.description),
          });
        }

        std::array<catalog, protocol_count> loaded;
        std::array<std::vector<std::uint16_t>, protocol_count> ranked;
        for (std::size_t i = 0; i < grouped.size(); ++i) {
          auto &entries = grouped[i];

          std::ranges::stable_sort(entries, prominence_greater);
          ranked[i].reserve(entries.size());
          for (const port_services &entry : entries) {
            ranked[i].push_back(entry.port);
          }

          std::ranges::sort(entries, {}, &port_services::port);
          if (const auto duplicate = std::ranges::adjacent_find(entries, {}, &port_services::port);
              duplicate != entries.end()) {
            return std::unexpected("duplicate service entry for port " + std::to_string(duplicate->port));
          }

          std::vector<std::uint16_t> keys;
          std::vector<port_services> values;
          keys.reserve(entries.size());
          values.reserve(entries.size());
          for (port_services &entry : entries) {
            keys.push_back(entry.port);
            values.push_back(std::move(entry));
          }
          loaded[i] = catalog(std::sorted_unique, std::move(keys), std::move(values));
        }

        store = std::move(loaded);
        prominence_order = std::move(ranked);
        return {};
      }

      [[nodiscard]] auto top(std::size_t count, protocol proto) const -> std::vector<std::uint16_t> {
        const auto &order = prominence_order[protocol_index(proto)];
        const std::size_t wanted = std::min(count, order.size());

        std::vector<std::uint16_t> result;
        result.reserve(wanted);
        for (std::size_t i = 0; i < wanted; ++i) {
          result.push_back(order[i]);
        }
        std::ranges::sort(result);
        return result;
      }

      [[nodiscard]] auto get_service(protocol proto, std::uint16_t port) const -> std::optional<std::string_view> {
        const auto &entries = store[protocol_index(proto)];
        const auto it = entries.find(port);
        if (it == entries.end()) {
          return std::nullopt;
        }
        return std::string_view{it->second.name};
      }

    private:
      static constexpr std::size_t protocol_count = 2;
      using catalog = std::flat_map<std::uint16_t, port_services>;

      std::array<catalog, protocol_count> store;
      std::array<std::vector<std::uint16_t>, protocol_count> prominence_order;

      [[nodiscard]] static constexpr auto protocol_index(protocol proto) noexcept -> std::size_t {
        return proto == protocol::tcp ? 0 : 1;
      }

      [[nodiscard]] static bool prominence_greater(const port_services &a, const port_services &b) noexcept {
        return a.prominence > b.prominence;
      }
  };

} // namespace trawl::ports
