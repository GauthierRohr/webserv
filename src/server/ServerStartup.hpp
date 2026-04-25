#pragma once

#include <map>
#include <vector>

#include "config/Config.hpp"
#include "socket/Socket.hpp"

/**
 * @brief Startup helpers for configuration, sockets, epoll, and signals.
 */
class ServerStartup {
   public:
	/**
	 * @brief Loads server blocks from configuration.
	 * @param argc Argument count from main.
	 * @param argv Argument vector from main.
	 * @param servers Output server configuration list.
	 * @return True on success, false on error.
	 */
	static bool loadServers(int argc, char* argv[], std::vector<ServerConfig>& servers);

	/**
	 * @brief Creates and starts listening sockets for configured servers.
	 * @param servers Parsed server configuration list.
	 * @param listenSockets Output list of created sockets.
	 * @return True on success, false on error.
	 */
	static bool createListenSockets(const std::vector<ServerConfig>& servers,
									std::vector<Socket*>& listenSockets);

	/**
	 * @brief Deletes all listening sockets and clears the list.
	 * @param listenSockets Socket list to release.
	 */
	static void cleanupListenSockets(std::vector<Socket*>& listenSockets);

	/**
	 * @brief Creates epoll fd and registers all listening sockets.
	 * @param listenSockets Sockets to register for EPOLLIN.
	 * @param listenFdMap Output map from fd to socket instance.
	 * @return Epoll file descriptor, or -1 on failure.
	 */
	static int setupEpollAndListening(const std::vector<Socket*>& listenSockets,
									  std::map<int, Socket*>& listenFdMap);

	/**
	 * @brief Installs process signal handlers used by the server loop.
	 */
	static void installSignalHandlers();

	/**
	 * @brief Returns whether the server loop should keep running.
	 * @return True while running, false when shutdown is requested.
	 */
	static bool isRunning();
};
