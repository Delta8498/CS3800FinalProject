#include "udpsock.h"
#include "config.h"

#include <cerrno>
#include <cstring>
#include <stdexcept>

#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>

namespace udplat {

	int errno_to_exception(int rv)
	{
		if(rv < 0)
		{
			throw std::runtime_error{std::strerror(rv)};
		}

		return rv;
	}

	int setup_socket(const config& app_config)
	{
		auto sockfd = ::socket(AF_INET, SOCK_DGRAM, 0);

		if(sockfd >= 0)
		{
			try
			{
				int True = 1;
				errno_to_exception(setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &True, sizeof(True)));
				//errno_to_exception(setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_LOOP, &True, sizeof(True)));
				errno_to_exception(setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, &app_config.sndbuf_size, sizeof(app_config.sndbuf_size)));
				errno_to_exception(setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, &app_config.rcvbuf_size, sizeof(app_config.rcvbuf_size)));

				auto f = errno_to_exception(fcntl(sockfd, F_GETFL, 0));
				errno_to_exception(fcntl(sockfd, F_SETFL, f | O_NONBLOCK));

				sockaddr_in local_addr;
				std::memset(&local_addr, 0, sizeof(local_addr));
				local_addr.sin_family = AF_INET;
				local_addr.sin_port = htons(app_config.port);
				local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

				errno_to_exception(bind(sockfd, reinterpret_cast<sockaddr*>(&local_addr), sizeof(local_addr)));

				ip_mreq multicast_request;
				std::memset(&multicast_request, 0, sizeof(multicast_request));
				multicast_request.imr_multiaddr.s_addr = inet_addr(app_config.mc.c_str());
				multicast_request.imr_interface.s_addr = inet_addr(app_config.nic.c_str());

				errno_to_exception(setsockopt(sockfd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &multicast_request, sizeof(multicast_request)));
			} catch(...) {
				close(sockfd);
				throw;
			}
		}
		else
		{
			errno_to_exception(sockfd);
		}

		return sockfd;
	}

}