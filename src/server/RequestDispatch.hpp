#pragma once

#include <map>
#include <string>
#include <vector>

#include "cgi_run/cgi.hpp"
#include "http_parse/RequestParser.hpp"
#include "router/Router.hpp"

/**
 * @brief Per-client runtime state tracked by the event loop.
 */
struct Client {
	int fd;
	int server_port;
	std::string read_buf;
	std::string write_buf;
	RequestParser parser;
	time_t last_activity;      // timeout inactivite
	time_t connection_start;   // timeout global de la requete

	/**
	 * @brief Builds a client state object.
	 * @param clientFd Accepted client file descriptor.
	 * @param port Listening port used for this connection.
	 */
	Client(int clientFd, int port) : fd(clientFd), server_port(port), last_activity(time(NULL)), connection_start(time(NULL)) {}
};

/**
 * @brief Request and response dispatch helpers used by the event loop.
 */
class RequestDispatch {
   public:
	/**
	 * @brief Handles readable client socket events.
	 * @param epfd Epoll file descriptor.
	 * @param fd Ready client file descriptor.
	 * @param client Client state object.
	 * @param router Shared router instance.
	 * @param ctx CGI context map keyed by CGI pipe fd.
	 * @param to_close Output list of client fds to close.
	 */
	static void handleReadableClientFd(int epfd,
									   int fd,
									   Client* client,
									   Router& router,
									   std::map<int, cgi_context*>& ctx,
									   std::vector<int>& to_close);

	/**
	 * @brief Flushes queued response bytes to a writable client socket.
	 * @param fd Ready client file descriptor.
	 * @param client Client state object.
	 * @param to_close Output list of client fds to close.
	 */
	static void handleWritableClientFd(int fd, Client* client, std::vector<int>& to_close);

	/**
	 * @brief Handles readable CGI pipe events and forwards CGI output.
	 * @param epfd Epoll file descriptor.
	 * @param fd Ready CGI pipe file descriptor.
	 * @param ctx CGI context map keyed by CGI pipe fd.
	 * @param clients Client state map keyed by client fd.
	 */
	static void handleCgiPipeReady(int epfd,
								   int fd,
								   std::map<int, cgi_context*>& ctx,
								   std::map<int, Client*>& clients);
};
