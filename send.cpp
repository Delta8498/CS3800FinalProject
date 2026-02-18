#include "send.h"

#include "config.h"
#include "results.h"
#include "udpsock.h"

#include <cstring>
#include <iostream>

#include <arpa/inet.h>
#include <unistd.h>

namespace udplat {

	void do_send(const struct config& app_config)
	{
		try {
			auto sockfd = setup_socket(app_config);
			sockaddr_in multicast_address;
			std::memset(&multicast_address, 0, sizeof(multicast_address));
			multicast_address.sin_family = AF_INET;
			multicast_address.sin_port = htons(app_config.port);
			multicast_address.sin_addr.s_addr = inet_addr(app_config.mc.c_str());

			std::size_t packets = 0;

			char payload[1400];

			auto [ns_between_packets, _unused] = calculate_time_bounds(app_config);

			while(packets++ < app_config.packet_count)
			{
				auto current = now();
				std::int64_t send_time = current.count();
				*(reinterpret_cast<std::int64_t*>(payload)) = send_time;

				auto sent_bytes = sendto(sockfd, payload, app_config.packet_size, 0, reinterpret_cast<sockaddr*>(&multicast_address), sizeof(multicast_address));

				auto next = current + ns_between_packets;

				// spin wait until...
				while(now() < next);
			}

			close(sockfd);

		} catch(const std::exception& e) {
			std::cerr << "Exception in send thread: " << e.what() << std::endl;
		}
	}
}