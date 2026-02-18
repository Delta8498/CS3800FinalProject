#include "results.h"

namespace udplat {
	std::chrono::nanoseconds now()
	{
		auto n = std::chrono::steady_clock::now();
		return n.time_since_epoch();
	}

	void process_latency(multicast_results& results, std::chrono::nanoseconds latency)
	{
		++results.packets_received;
		results.latency_sum += latency;
		results.latency_sum_sq += latency.count() * latency.count();

		results.latency_min = std::min(results.latency_min, latency);
		results.latency_max = std::max(results.latency_max, latency);

		if(latency < std::chrono::microseconds{50})
		{
			++results.lte_50us;
		}
		else if(latency > std::chrono::microseconds{100})
		{
			++results.lte_100us;
		}
		else if(latency > std::chrono::microseconds{500})
		{
			++results.lte_500us;
		}
		else if(latency > std::chrono::milliseconds{1})
		{
			++results.lte_1ms;
		}
		else
		{
			++results.gt_1ms;
		}
	}
}