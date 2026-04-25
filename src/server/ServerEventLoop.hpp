#pragma once

#include <map>

#include "cgi_run/cgi.hpp"
#include "router/Router.hpp"
#include "socket/Socket.hpp"

struct Client;

/**
 * @brief Epoll-driven server event loop.
 */
class ServerEventLoop {
   public:
	/**
	 * @brief Runs the main epoll loop until shutdown.
	 * @param epfd Epoll file descriptor.
	 * @param listenFdMap Map of listening fd to socket instance.
	 * @param router Shared router instance.
	 * @param clients Client state map keyed by client fd.
	 * @param ctx CGI context map keyed by CGI pipe fd.
	 * @return 0 on clean exit, non-zero on loop error.
	 */
	static int run(int epfd,
				   std::map<int, Socket*>& listenFdMap,
				   Router& router,
				   std::map<int, Client*>& clients,
				   std::map<int, cgi_context*>& ctx);
	static void EventCgi(int epfd, std::map<int, Client*>& clients, std::map<int, cgi_context*>& ctx);
	static void NewConnection(int epfd, int fd, std::map<int, Client*>& clients, std::map<int, Socket*>& listenFdMap);
	/**
	 * @brief Removes and closes a client fd, then frees its state.
	 * @param epfd Epoll file descriptor.
	 * @param fd Client file descriptor.
	 * @param clients Client state map keyed by client fd.
	 */
	static void closeClientFd(int epfd, int fd, std::map<int, Client*>& clients);
};
