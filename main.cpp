
#include "config.h"
#include "results.h"
#include "udpsock.h"
#include "send.h"
#include "receive.h"

#include <iostream>


using namespace udplat;

int main(int argc, char** argv)
{
	auto cfg = udplat::configuration_from_cmd_line({argv, argv + argc});
	if(cfg)
	{
		std::promise<multicast_results> promise;
		auto resf = promise.get_future();

		std::promise<void> rx_ready_promise;
		auto rx_ready_fut = rx_ready_promise.get_future();

		std::thread rx{
			[&] () {
				do_receive(*cfg, parse_receive_mode(cfg->mode), rx_ready_promise, promise);
			}
		};

		rx_ready_fut.wait();

		std::thread tx{
			[&] () {
				do_send(*cfg);
			}
		};

		tx.join();
		rx.join();

		auto results = resf.get();
		results.expected_packets = cfg->packet_count;
		std::cout << std::format("{}", results) << '\n';
	}
}