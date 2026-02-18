#include "poll.h"
#include "config.h"
#include "udpsock.h"

#include <cstring>
#include <iostream>

#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace udplat {
	void do_poll(const config& app_config, std::promise<void>& rx_ready, std::promise<multicast_results> &promise)
	{
		multicast_results results;

		try
		{
			auto sockfd = setup_socket(app_config);

			pollfd pfd;
			std::memset(&pfd, 0, sizeof(pfd));
			pfd.fd = sockfd;
			pfd.events = POLLIN;

			auto [_unused, timeout] = calculate_time_bounds(app_config);

			auto stop_time = now() + timeout;

			rx_ready.set_value();

			while(now() <= stop_time && results.packets_received < app_config.packet_count)
			{
				if(auto ret = poll(&pfd, 1, 50) > 0)
				{
					if(pfd.revents & POLLIN)
					{
						char rcvbuf[1400];
						auto len = recv(sockfd, rcvbuf, sizeof(rcvbuf), 0);

						if(len > 0)
						{
							auto sent_timestamp = *(reinterpret_cast<std::int64_t*>(rcvbuf));
							auto latency = now() - std::chrono::nanoseconds{sent_timestamp};
							process_latency(results, latency);
						}
					}
				}
			}

			close(sockfd);
		} catch(const std::exception& e) {
			std::cerr << "Exception in poll thread: " << e.what() << std::endl;
		}

		results.name = "poll";
		promise.set_value(results);
	}
}