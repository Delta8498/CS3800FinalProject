#pragma once

namespace udplat {

	int errno_to_exception(int rv);
	int setup_socket(const struct config& app_config);

}