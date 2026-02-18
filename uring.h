#pragma once 

#include "results.h"
#include <future>

namespace udplat {
	void do_uring(const struct config& app_config, std::promise<void>& rx_ready, std::promise<multicast_results> &promise);
}