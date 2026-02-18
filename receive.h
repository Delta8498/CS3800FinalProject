#pragma once

#include "results.h"

#include <future>

namespace udplat {

	enum class receive_mode
	{
		poll,
		epoll,
		io_uring
	};

	receive_mode parse_receive_mode(const std::string& mode_str);

	void do_receive(const struct config& app_config, receive_mode mode, std::promise<void>& rx_ready, std::promise<multicast_results>& promise);

}