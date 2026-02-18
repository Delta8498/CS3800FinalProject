#include "poll.h"
#include "config.h"
#include "udpsock.h"

#include <cstring>
#include <iostream>

#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace udplat {

	void do_epoll(const config& app_config, std::promise<void>& rx_ready, std::promise<multicast_results> &promise)
	{
		multicast_results results;

		try
		{
			auto sockfd = setup_socket(app_config);
			auto epoll_fd = epoll_create(1);

			epoll_event ev;
			std::memset(&ev, 0, sizeof(ev));
			ev.events = EPOLLIN;
			ev.data.fd = sockfd;

			errno_to_exception(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sockfd, &ev));

			auto [_unused, timeout] = calculate_time_bounds(app_config);

			auto stop_time = now() + timeout;

			epoll_event events[10];

			rx_ready.set_value();

			while(now() <= stop_time && results.packets_received < app_config.packet_count)
			{
				int nfds = epoll_wait(epoll_fd, events, 10, 50);

				for(int n = 0; n < nfds; ++n)
				{
					if(events[n].data.fd == sockfd)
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

			close(epoll_fd);
			close(sockfd);
		} catch(const std::exception& e) {
			std::cerr << "Exception in poll thread: " << e.what() << std::endl;
		}

		results.name = "epoll";
		promise.set_value(results);
	}

}