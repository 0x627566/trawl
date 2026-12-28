#pragma once
#include "net/protocol.hpp"
#include "ports/port_list.hpp"
#include "target/target.hpp"
#include <chrono>
#include <cstdint>

namespace trawl::probe {
  struct result {
      ports::state status{ports::state::unknown};
      std::chrono::nanoseconds elapsed{};
  };

  struct probe_instance {
      target::target *trg = nullptr;
      std::uint16_t port = 0;
      net::protocol protocol = net::protocol::tcp;
  };

} // namespace trawl::probe
