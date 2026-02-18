#include "uring.h"
#include "config.h"
#include "udpsock.h"

#include <cstring>
#include <iostream>
#include <vector>
#include <cstdint>

#include <arpa/inet.h>


#if defined WITH_URING
#include <liburing.h>

namespace udplat {
	void do_uring(const config& app_config, std::promise<void>& rx_ready, std::promise<multicast_results> &promise)
	{
		multicast_results results;

		try
		{
			auto sockfd = setup_socket(app_config);

			constexpr int queue_depth = 32;
			constexpr size_t buffer_size = 1560;

			__kernel_timespec to = {
				.tv_sec = 0,
				.tv_nsec = std::chrono::milliseconds{500}.count()
			};

			io_uring ring;
			errno_to_exception(io_uring_queue_init(queue_depth, &ring, 0));

			auto [_unused, timeout] = calculate_time_bounds(app_config);
			auto stop_time = now() + timeout;

			// Allocate buffers and message structures for batching
			std::vector<char> rcvbufs(queue_depth * buffer_size);
			std::vector<struct iovec> iovecs(queue_depth);
			std::vector<struct sockaddr_in> addrs(queue_depth);
			std::vector<struct msghdr> msgs(queue_depth);

			// Initialize message structures
			for (int i = 0; i < queue_depth; ++i) {
				iovecs[i] = {
					.iov_base = rcvbufs.data() + i * buffer_size,
					.iov_len = buffer_size
				};
				msgs[i] = {
					.msg_name = &addrs[i],
					.msg_namelen = sizeof(addrs[i]),
					.msg_iov = &iovecs[i],
					.msg_iovlen = 1,
					.msg_control = nullptr,
					.msg_controllen = 0,
					.msg_flags = 0
				};
			}

			// Pre-populate the submission queue with all queue_depth receive operations
			for (int i = 0; i < queue_depth; ++i) {
				struct io_uring_sqe* sqe = io_uring_get_sqe(&ring);
				io_uring_prep_recvmsg(sqe, sockfd, &msgs[i], 0);
				io_uring_sqe_set_data(sqe, (void*)(uintptr_t)i);
			}
			io_uring_submit(&ring);

			rx_ready.set_value();

			// Main event loop
			while(now() <= stop_time && results.packets_received < app_config.packet_count)
			{
				io_uring_cqe* cqe = nullptr;
				auto ret = io_uring_wait_cqe_timeout(&ring, &cqe, &to);

				if (ret == 0)
				{
					// Process all available completions in a batch
					io_uring_cqe* head;
					unsigned head_index = 0;
					bool needs_submit = false;

					io_uring_for_each_cqe(&ring, head_index, head) {
						if (head->res > 0)
						{
							auto idx = reinterpret_cast<std::size_t>(io_uring_cqe_get_data(head));
							auto sent_timestamp = *(reinterpret_cast<std::int64_t*>(rcvbufs.data() + idx * buffer_size));
							auto latency = now() - std::chrono::nanoseconds{sent_timestamp};
							process_latency(results, latency);
						}

						// Mark this completion as seen
						io_uring_cqe_seen(&ring, head);

						// Resubmit a new receive for this slot
						auto* sqe = io_uring_get_sqe(&ring);
						if (sqe)
						{
							auto idx = reinterpret_cast<std::size_t>(io_uring_cqe_get_data(head));
							io_uring_prep_recvmsg(sqe, sockfd, &msgs[idx], 0);
							io_uring_sqe_set_data(sqe, (void*)(uintptr_t)idx);
							needs_submit = true;
						}
					}

					// Submit all the new operations at once
					if (needs_submit) {
						io_uring_submit(&ring);
					}
				}
			}

			close(sockfd);
		} catch(const std::exception& e) {
			std::cerr << "Exception in uring thread: " << e.what() << std::endl;
		}

		results.name = "io_uring";
		promise.set_value(results);
	}
}

#else
namespace udplat {
	void do_uring(const config&, std::promise<multicast_results> &promise)
	{
		std::cerr << "io_uring support not compiled in.\n";
		promise.set_value(multicast_results{});
	}
}

#endif