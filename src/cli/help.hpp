#pragma once
#include "config.hpp"
#include <print>
namespace trawl::cli {
  inline auto print_header() -> void {
    std::println("trawl {}", trawl_version);
    std::println("Usage: trawl [scan|discover|trace] [Options] <target specification>");
  }

  inline auto print_target_specification() -> void {
    std::println("TARGET SPECIFICATION:");
    std::println("  Hostnames, IPv4 addresses, IPv4/IPv6 CIDR ranges");
    std::println("  Ex: example.com, 192.168.0.1, 192.168.0.0/24");
    std::println("  -r <file>: Read targets (one per line) from <file>");
  }

  inline auto print_host_discovery() -> void {
    std::println("HOST DISCOVERY:");
    std::println("  -np : Treat all hosts as online -- skip host discovery");
    std::println("  -Pi: ICMP echo discovery");
    std::println("  -Pt[ports]: TCP discovery on the given ports (default: 80,443,22)");
    std::println("    Ex: -Pt; -Pt80,443; -Pt 80,443");
  }

  inline auto print_scan_techniques() -> void {
    std::println("SCAN TECHNIQUES:");
    std::println("  Default: TCP connect scan");
    std::println("  -sT: TCP connect scan");
    std::println("  -sU: UDP scan");
  }

  inline auto print_scan_performance() -> void {
    std::println("SCAN PERFORMANCE:");
    std::println("  --parallelism <n>: Maximum probes in flight globally (default: 300)");
    std::println("  --target-parallelism <n>: Maximum probes in flight per target (default: 300)");
    std::println("  --max-rate <n>: Maximum global probe send rate per second (0 disables, default: 0)");
    std::println("  --min-rate <n>: Minimum global probe send rate per second (0 disables, default: 0)");
    std::println("  --scan-delay <ms>: Minimum delay between probes to the same target");
    std::println("  --max-scan-delay <ms>: Cap on adaptive scan delay growth (default: 1000)");
  }

  inline auto print_port_specification() -> void {
    std::println("PORT SPECIFICATION AND SCAN ORDER:");
    std::println("  -p, --port <port ranges>: Only scan specified ports");
    std::println("    Ex: -p 22; -p 1-65535; -p 80,443; -p80,443");
    std::println("  -p-: Scan all 65535 ports");
    std::println("  --top-ports <number>: Scan <number> most common ports");
    std::println("  --top-ports=<number>: Same as above");
  }

  inline auto print_misc() -> void {
    std::println("MISC:");
    std::println("  -h, --help: Print this help summary page");
  }

  inline auto print_examples() -> void {
    std::println("EXAMPLES:");
    std::println("  trawl -p 80,443 example.com");
    std::println("  trawl -Pi example.com");
    std::println("  trawl -Pt80,443 example.com");
    std::println("  trawl scan --top-ports 100 192.168.0.0/24");
  }

  inline void print_help() {
    print_header();
    print_target_specification();
    print_host_discovery();
    print_scan_techniques();
    print_scan_performance();
    print_port_specification();
    print_misc();
    print_examples();
  }

}
