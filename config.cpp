#include "config.h"

#include <algorithm>
#include <iostream>

#include <arpa/inet.h>

namespace udplat {

	namespace {
		std::optional<config> valid_configuration(config& app_config)
		{
			using namespace std::string_literals;
			auto supported_modes = { "poll"s, "epoll"s, "io_uring"s};
			auto supported = std::find(supported_modes.begin(), supported_modes.end(), app_config.mode);

			if(supported == supported_modes.end())
			{
				std::cerr << "Unknown mode: " << app_config.mode << " supported modes are: [ ";
				for(const auto& m : supported_modes)
				{
					std::cerr << m << " ";
				}

				std::cerr << "]\n";
				return std::nullopt;
			}

			std::uint16_t smallest_allowed_packet = 64, largest_allowed_packet = 1368;
			app_config.packet_size = std::clamp(app_config.packet_size, smallest_allowed_packet, largest_allowed_packet);

			if(app_config.mc.empty())
			{
				std::cerr << "Missing multicast address.\n";
				return std::nullopt;
			}

			in_addr addr;
			if(inet_aton(app_config.mc.c_str(), &addr) == 0)
			{
				std::cerr << "Invalid multicast address: " << app_config.mc << '\n';
				return std::nullopt;
			}

			if(app_config.nic.empty())
			{
				std::cerr << "Missing local interface.\n";
				return std::nullopt;
			}

			if(inet_aton(app_config.nic.c_str(), &addr) == 0)
			{
				std::cerr << "Invalid local interface address: " << app_config.nic << '\n';
				return std::nullopt;
			}

			return app_config;
		}
	}

	std::optional<config> configuration_from_cmd_line(const std::vector<std::string>& args)
	{
		config app_config;

		auto has_next = [&] (std::size_t idx) {
			return idx+1 < args.size();
		};

		for(std::size_t x = 1; x < args.size(); ++x)
		{
			if(args[x] == "--mode" && has_next(x))
			{
				app_config.mode = args[++x];
			}
			else if(args[x] == "--mc" && has_next(x))
			{
				app_config.mc = args[++x];
			}
			else if(args[x] == "--nic" && has_next(x))
			{
				app_config.nic = args[++x];
			}
			else if(args[x] == "--port" && has_next(x))
			{
				app_config.port = std::stoi(args[++x]);
			}
			else if(args[x] == "--packet-size" && has_next(x))
			{
				app_config.packet_size = std::stoi(args[++x]);
			}
			else if(args[x] == "--pps" && has_next(x))
			{
				app_config.packets_per_second = std::stoi(args[++x]);
			}
			else if(args[x] == "--packet-count" && has_next(x))
			{
				app_config.packet_count = std::stoi(args[++x]);
			}
			else if(args[x] == "--sndbuf" && has_next(x))
			{
				app_config.sndbuf_size = std::stoi(args[++x]);
			}
			else if(args[x] == "--rcvbuf" && has_next(x))
			{
				app_config.rcvbuf_size = std::stoi(args[++x]);
			}
		}

		auto rv = valid_configuration(app_config);

		if(!rv)
		{
			std::cerr << "Usage: udplat --mode <poll|epoll|io_uring> --mc <multicast_address> --nic <local_interface> [--port <port>] [--packet-size <size>] [--pps <packets_per_second>] [--packet-count <count>] [--sndbuf <size>] [--rcvbuf <size>]\n";
		}

		return rv;
	}

	std::pair<std::chrono::nanoseconds, std::chrono::nanoseconds> calculate_time_bounds(const config& app_config)
	{
		auto ns_between_packets = std::chrono::nanoseconds{1 + (1'000'000'000 / app_config.packets_per_second)};
		auto total_time = std::chrono::nanoseconds{ns_between_packets.count() * app_config.packet_count} + std::chrono::seconds{2};

		return {ns_between_packets, total_time};
	}
}