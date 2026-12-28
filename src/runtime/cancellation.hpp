#pragma once
#include <stop_token>
namespace trawl {
  class cancellation_manager {
    public:
      cancellation_manager() = default;

      cancellation_manager(const cancellation_manager &) = delete;
      auto operator=(const cancellation_manager &) -> cancellation_manager & = delete;

      auto stop() -> void { stop_source.request_stop(); }

      [[nodiscard]] auto get_token() const -> std::stop_token { return stop_source.get_token(); }

    private:
      std::stop_source stop_source;
  };

} // namespace trawl
