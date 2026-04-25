#include "server/ServerStartup.hpp"

#include <sys/epoll.h>
#include <unistd.h>

#include <csignal>
#include <iostream>
#include <map>
#include <vector>

#include "config/ConfigParser.hpp"
#include "debug_print/DebugPrint.hpp"

static volatile sig_atomic_t g_running = 1;

void onSignal(int)
{
	g_running = 0;
}

bool ServerStartup::isRunning()
{
	return g_running != 0;
}

void ServerStartup::installSignalHandlers()
{
	g_running = 1;
	std::signal(SIGINT, onSignal);
	std::signal(SIGTERM, onSignal);
	std::signal(SIGPIPE, SIG_IGN);
}

bool ServerStartup::loadServers(int argc, char* argv[], std::vector<ServerConfig>& servers)
{
	std::string configPath;

	if (argc == 2)
	{
		configPath = argv[1];
	}
	else if (argc == 1)
	{
		configPath = "conf/default.conf";
	}
	else
	{
		std::cout << "Incorrect input. Try : ./webserv [configuration file]" << std::endl;
		return false;
	}

	ConfigParser configParser;

	try
	{
		servers = configParser.parse(configPath);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Config error: " << e.what() << std::endl;
		return false;
	}

	if (servers.empty())
	{
		std::cerr << "No server blocks found in " << configPath << std::endl;
		return false;
	}

	return true;
}

bool ServerStartup::createListenSockets(const std::vector<ServerConfig>& servers,
										std::vector<Socket*>& listenSockets)
{
	std::map<int, bool> bound;

	for (std::size_t i = 0; i < servers.size(); ++i)
	{
		if (bound.count(servers[i].port))
		{
			std::cout << Debug::ts() << servers[i].server_name << " listening on " << servers[i].host
					  << ":" << servers[i].port << std::endl;
			continue;
		}

		bound[servers[i].port] = true;

		Socket* s = NULL;
		try
		{
			s = new Socket(servers[i]);
			s->bind();
			s->listen();
			listenSockets.push_back(s);
			std::cout << Debug::ts() << servers[i].server_name << " listening on " << servers[i].host
					  << ":" << servers[i].port << std::endl;
		} catch (const std::exception& e)
		{
			std::cerr << Debug::ts() << "Socket error: " << e.what() << std::endl;
			delete s;
			return false;
		}
	}

	return true;
}

void ServerStartup::cleanupListenSockets(std::vector<Socket*>& listenSockets)
{
	for (std::size_t i = 0; i < listenSockets.size(); ++i)
		delete listenSockets[i];
	listenSockets.clear();
}

int ServerStartup::setupEpollAndListening(const std::vector<Socket*>& listenSockets,
										  std::map<int, Socket*>& listenFdMap)
{
	int epfd = epoll_create1(0);
	if (epfd < 0)
		return -1;

	for (std::size_t i = 0; i < listenSockets.size(); ++i)
	{
		struct epoll_event ev;
		ev.events  = EPOLLIN;
		ev.data.fd = listenSockets[i]->getFd();
		if (epoll_ctl(epfd, EPOLL_CTL_ADD, listenSockets[i]->getFd(), &ev) < 0)
		{
			::close(epfd);
			return -1;
		}
		listenFdMap[listenSockets[i]->getFd()] = listenSockets[i];
	}

	return epfd;
}
