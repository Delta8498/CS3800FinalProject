#pragma once

#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <string_view>


namespace udplat {
	struct multicast_results
	{
		std::size_t expected_packets = 0;
		std::size_t packets_received = 0;
		std::chrono::nanoseconds latency_sum = std::chrono::nanoseconds::zero();
		std::size_t latency_sum_sq = 0;
		std::chrono::nanoseconds latency_max = std::chrono::nanoseconds::zero();
		std::chrono::nanoseconds latency_min = std::chrono::hours{24};

		std::size_t lte_50us = 0;
		std::size_t lte_100us = 0;
		std::size_t lte_500us = 0;
		std::size_t lte_1ms = 0;
		std::size_t gt_1ms = 0;

		std::string name;
	};

	std::chrono::nanoseconds now();
	void process_latency(multicast_results& results, std::chrono::nanoseconds latency);
}

template<>
struct std::formatter<udplat::multicast_results> : std::formatter<std::string_view>
{
	auto format(const udplat::multicast_results& result, std::format_context& ctx) const
	{
		std::string output;
		double avg = result.packets_received ?
			result.latency_sum.count() / static_cast<double>(result.packets_received) :
			0;

		output += "Results for: " + result.name + '\n';

		output += "Packets Received: " + std::to_string(result.packets_received) + ' ' + std::to_string((double(result.packets_received) / result.expected_packets) * 100.0) + "%\n";
		output += "Latency Min:      " + std::to_string(result.latency_min.count()) + '\n';
		output += "Latency Avg:      " + std::to_string(avg) + '\n';
		output += "Latency Max:      " + std::to_string(result.latency_max.count()) + '\n';
		output += "Latency StdDev:   " + std::to_string(result.packets_received > 1 ?
			std::sqrt((static_cast<double>(result.latency_sum_sq) / static_cast<double>(result.packets_received)) -
						(avg * avg))
			: 0) + '\n';

		output += "  <50us| <100us| <500us|   <1ms|   >1ms\n";
		output += std::to_string(result.lte_50us) + '|' +
					std::to_string(result.lte_100us) + '|' +
					std::to_string(result.lte_500us) + '|' +
					std::to_string(result.lte_1ms) + '|' +
					std::to_string(result.gt_1ms);

		return std::formatter<std::string_view>::format(output, ctx);
	}
};