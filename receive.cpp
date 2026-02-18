#include "receive.h"
#include "epoll.h"
#include "poll.h"
#include "uring.h"

namespace udplat {

	receive_mode parse_receive_mode(const std::string& mode_str)
	{
		if(mode_str == "poll")
		{
			return receive_mode::poll;
		}
		else if(mode_str == "epoll")
		{
			return receive_mode::epoll;
		}
		else if(mode_str == "io_uring")
		{
			return receive_mode::io_uring;
		}
		else
		{
			throw std::runtime_error{"Unknown receive mode: " + mode_str};
		}
	}

	void do_receive(const struct config& app_config, receive_mode mode, std::promise<void>& rx_ready, std::promise<multicast_results>& promise)
	{
		switch(mode)
		{
			case receive_mode::poll:
				return do_poll(app_config, rx_ready, promise);
			case receive_mode::epoll:
				return do_epoll(app_config, rx_ready, promise);
			case receive_mode::io_uring:
				return do_uring(app_config, rx_ready, promise);
		}
	}

}