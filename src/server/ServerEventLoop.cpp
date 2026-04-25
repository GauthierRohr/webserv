#include "server/ServerEventLoop.hpp"

#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <iostream>
#include <vector>

#include "debug_print/DebugPrint.hpp"
#include "response/ResponseBuilder.hpp"
#include "server/RequestDispatch.hpp"
#include "server/ServerStartup.hpp"

void ServerEventLoop::closeClientFd(int epfd, int fd, std::map<int, Client*>& clients)
{
	if (!clients.count(fd))
		return;
	epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
	::close(fd);
	delete clients[fd];
	clients.erase(fd);
}

void ServerEventLoop::EventCgi(int epfd, std::map<int, Client*>& clients, std::map<int, cgi_context*>& ctx)
{
	for (std::map<int, cgi_context*>::iterator it = ctx.begin(); it != ctx.end();)
	{
		cgi_context* cgi = it->second;
		if (time(NULL) - cgi->start_cgi > 3)
		{
			epoll_ctl(epfd, EPOLL_CTL_DEL, it->first, NULL);
			::close(it->first);

			if (cgi->fd_stdin != -1)
			{
				epoll_ctl(epfd, EPOLL_CTL_DEL, cgi->fd_stdin, NULL);
				::close(cgi->fd_stdin);
				ctx.erase(cgi->fd_stdin);
			}
			kill(cgi->pid, SIGKILL);
			waitpid(cgi->pid, NULL, 0);

			if (clients.count(cgi->fd_client))
			{
				Client* cgi_client = clients[cgi->fd_client];
				if (cgi_client->write_buf.empty())
				{
					cgi_client->write_buf = ResponseBuilder::makeErrorResponse(504, "Gateway Timeout", cgi->server);
					struct epoll_event mev;
					mev.events	= EPOLLIN | EPOLLOUT;
					mev.data.fd = cgi->fd_client;
					epoll_ctl(epfd, EPOLL_CTL_MOD, cgi->fd_client, &mev);
				}
			}
			delete cgi;
			ctx.erase(it++);
		} else
			++it;
	}
}

void ServerEventLoop::NewConnection(int epfd, int fd, std::map<int, Client*>& clients, std::map<int, Socket*>& listenFdMap)
{
	Socket* listenSock = listenFdMap[fd];
	int client_fd	   = listenSock->accept();
	if (client_fd < 0)
		return;
	struct epoll_event cev;
	cev.events	= EPOLLIN;
	cev.data.fd = client_fd;
	if (epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &cev) < 0)
	{
		::close(client_fd);
		return;
	}
	clients[client_fd] = new Client(client_fd, listenSock->getPort());
	std::cout << Debug::ts() << "New connection fd=" << client_fd
			  << " on port " << listenSock->getPort() << std::endl;
}

int ServerEventLoop::run(int epfd,
						 std::map<int, Socket*>& listenFdMap,
						 Router& router,
						 std::map<int, Client*>& clients,
						 std::map<int, cgi_context*>& ctx)
{
	struct epoll_event events[64];
	while (ServerStartup::isRunning())
	{
		int nready = epoll_wait(epfd, events, 64, 1000);
		if (nready < 0)
		{
			if (!ServerStartup::isRunning())
				break;
			std::cerr << "epoll_wait() error" << std::endl;
			return 1;
		}
		std::vector<int> to_close;
		for (int i = 0; i < nready; ++i)
		{
			int fd = events[i].data.fd;
			if (listenFdMap.count(fd))
			{
				NewConnection(epfd, fd, clients, listenFdMap);
				continue;
			}
			if (ctx.count(fd))
			{
				RequestDispatch::handleCgiPipeReady(epfd, fd, ctx, clients);
				continue;
			}
			if (!clients.count(fd))
				continue;
			Client* client = clients[fd];
			if (events[i].events & EPOLLIN)
				RequestDispatch::handleReadableClientFd(epfd, fd, client, router, ctx, to_close);
			if (events[i].events & EPOLLOUT)
				RequestDispatch::handleWritableClientFd(fd, client, to_close);
			if (events[i].events & (EPOLLHUP | EPOLLERR))
				to_close.push_back(fd);
		}
		EventCgi(epfd, clients, ctx);
		for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
		{
			if (time(NULL) - it->second->last_activity > 60 ||
				time(NULL) - it->second->connection_start > 120)
				to_close.push_back(it->first);
		}
		for (std::size_t i = 0; i < to_close.size(); ++i)
			closeClientFd(epfd, to_close[i], clients);
	}
	return 0;
}
