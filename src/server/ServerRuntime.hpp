#pragma once

/**
 * @brief Main server runtime entrypoint.
 */
class ServerRuntime {
   public:
	/**
	 * @brief Bootstraps and runs the server.
	 * @param argc Argument count from main.
	 * @param argv Argument vector from main.
	 * @return 0 on success, non-zero on error.
	 */
	static int run(int argc, char* argv[]);
};
