#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace udplat {

	struct config
	{
		std::string mode;
		std::string mc;
		std::string nic;
		std::uint16_t port = 9200;
		std::uint16_t packet_size = 128;
		std::size_t packets_per_second = 1000;
		std::size_t packet_count = 10000;
		int sndbuf_size = 1048576 * 2;
		int rcvbuf_size = 1048576 * 8;
	};

	std::optional<config> configuration_from_cmd_line(const std::vector<std::string>& args);
	std::pair<std::chrono::nanoseconds, std::chrono::nanoseconds> calculate_time_bounds(const config& app_config);
}