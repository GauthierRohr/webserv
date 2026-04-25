#include "server/ServerRuntime.hpp"

#include <unistd.h>

#include <cstring>
#include <iostream>
#include <map>
#include <vector>

#include "config/Config.hpp"
#include "server/RequestDispatch.hpp"
#include "server/ServerEventLoop.hpp"
#include "server/ServerStartup.hpp"
#include "socket/Socket.hpp"

static void cleanupRuntime(int epfd,
						   std::map<int, Client*>& clients,
						   std::map<int, cgi_context*>& ctx,
						   std::vector<Socket*>& listenSockets)
{
	if (epfd >= 0)
		::close(epfd);

	std::cout << "\nShutting down." << std::endl;

	for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
	{
		::close(it->first);
		delete it->second;
	}
	clients.clear();

	for (std::map<int, cgi_context*>::iterator it = ctx.begin(); it != ctx.end(); ++it)
	{
		::close(it->first);
		delete it->second;
	}
	ctx.clear();

	ServerStartup::cleanupListenSockets(listenSockets);
}

int ServerRuntime::run(int argc, char* argv[])
{
	std::vector<ServerConfig> servers;
	if (!ServerStartup::loadServers(argc, argv, servers))
		return 1;

	std::vector<Socket*> listenSockets;
	if (!ServerStartup::createListenSockets(servers, listenSockets))
	{
		ServerStartup::cleanupListenSockets(listenSockets);
		return 1;
	}

	Router router(servers);
	ServerStartup::installSignalHandlers();

	std::map<int, Socket*> listenFdMap;
	int epfd = ServerStartup::setupEpollAndListening(listenSockets, listenFdMap);
	if (epfd < 0)
	{
		std::cerr << "epoll setup failed: " << std::strerror(errno) << std::endl;
		ServerStartup::cleanupListenSockets(listenSockets);
		return 1;
	}

	std::map<int, Client*> clients;
	std::map<int, cgi_context*> ctx;

	int code = ServerEventLoop::run(epfd, listenFdMap, router, clients, ctx);
	cleanupRuntime(epfd, clients, ctx, listenSockets);
	return code;
}
