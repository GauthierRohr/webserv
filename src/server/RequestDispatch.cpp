#include "server/RequestDispatch.hpp"

#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <csignal>
#include <iostream>
#include <sstream>

#include "debug_print/DebugPrint.hpp"
#include "response/ResponseBuilder.hpp"
#include "static_file/StaticFileHandler.hpp"
static std::string handlePost(const RequestParser& parser, const RouteConfig& route, const ServerConfig* server)
{
	if (route.upload_path.empty())
		return ResponseBuilder::makeErrorResponse(405, "Method Not Allowed", server);

	const std::string& body = parser.getBody();
	const std::string& ct	= parser.getcontentType();
	std::string filename;
	std::string content;

	if (ct.find("multipart/form-data") != std::string::npos)
	{
		size_t b_pos = ct.find("boundary=");
		if (b_pos == std::string::npos)
			return ResponseBuilder::makeErrorResponse(400, "Bad Request", server);
		std::string boundary = "--" + ct.substr(b_pos + 9);

		size_t fn_pos = body.find("filename=\"");
		if (fn_pos != std::string::npos)
		{
			fn_pos += 10;
			size_t fn_end = body.find("\"", fn_pos);
			if (fn_end != std::string::npos)
				filename = body.substr(fn_pos, fn_end - fn_pos);
		}

		size_t sep = body.find("\r\n\r\n");
		if (sep == std::string::npos)
			return ResponseBuilder::makeErrorResponse(400, "Bad Request", server);
		sep += 4;

		size_t end = body.find("\r\n" + boundary, sep);
		if (end == std::string::npos)
			end = body.size();
		content = body.substr(sep, end - sep);
	} else
	{
		filename = parser.getPath().substr(parser.getPath().rfind('/') + 1);
		content	 = body;
	}

	if (filename.empty())
		return ResponseBuilder::makeErrorResponse(400, "Bad Request", server);

	std::string dest = route.upload_path + "/" + filename;
	int fd			 = open(dest.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		return ResponseBuilder::makeErrorResponse(500, "Internal Server Error", server);
	write(fd, content.c_str(), content.size());
	close(fd);

	std::ostringstream r;
	r << "HTTP/1.1 201 Created\r\n"
	  << "Content-Length: 0\r\n"
	  << "Connection: close\r\n\r\n";
	return r.str();
}
static std::string handleDelete(const RequestParser& parser, const RouteConfig& route, const ServerConfig* server)
{
	std::string filePath = StaticFileHandler::resolvePath(parser.getPath(), route);
	if (filePath.empty())
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);

	struct stat st;
	if (stat(filePath.c_str(), &st) != 0)
		return ResponseBuilder::makeErrorResponse(404, "Not Found", server);
	if (!S_ISREG(st.st_mode))
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);
	if (remove(filePath.c_str()) != 0)
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);

	std::ostringstream r;
	r << "HTTP/1.1 204 No Content\r\n"
	  << "Content-Length: 0\r\n"
	  << "Connection: close\r\n\r\n";
	return r.str();
}
static void launchCgi(int epfd, int fd, std::map<int, cgi_context*>& ctx, Client* client, const ServerConfig* server, const RouteConfig& route)
{
	cgi_runner c;
	if (c.InitEnv(client->parser, route) == NOT_FOUND)
		client->write_buf = ResponseBuilder::makeErrorResponse(404, "Not find script", server);
	else
	{
		cgi_pipe pip = c.executeCgi(client->parser);
		if (pip._pid == -1)
			client->write_buf = ResponseBuilder::makeErrorResponse(500, "Error fork", server);
		else
		{
			cgi_context* temp = new cgi_context();
			temp->fd_client	  = fd;
			temp->pid		  = pip._pid;
			temp->start_cgi	  = time(NULL);
			struct epoll_event cgi_ev;
			cgi_ev.events  = EPOLLIN;
			cgi_ev.data.fd = pip.fdout;
			if (epoll_ctl(epfd, EPOLL_CTL_ADD, pip.fdout, &cgi_ev) < 0)
			{
				kill(temp->pid, SIGKILL);
				waitpid(temp->pid, NULL, 0);
				::close(pip.fdout);
				delete temp;
				client->write_buf = ResponseBuilder::makeErrorResponse(500, "Internal Server Error", server);
			} else
			{
				ctx[pip.fdout] = temp;
				temp->body_buf = client->parser.getBody();
				temp->fd_stdin = pip.fdin;
				if (!temp->body_buf.empty())
				{
					struct epoll_event sin_ev;
					sin_ev.events  = EPOLLOUT;
					sin_ev.data.fd = pip.fdin;
					if (epoll_ctl(epfd, EPOLL_CTL_ADD, pip.fdin, &sin_ev) < 0)
					{
						close(pip.fdin);
						temp->fd_stdin = -1;
					} else
						ctx[pip.fdin] = temp;
				} else
				{
					close(pip.fdin);
					temp->fd_stdin = -1;
				}
			}
		}
	}
}

static void handleRequest(int epfd, int fd, std::map<int, cgi_context*>& ctx, Client* client, Router& router, const ServerConfig* server)
{
	const std::string& path	  = client->parser.getPath();
	const std::string& method = client->parser.getMethod();
	const std::string& host	  = client->parser.getHost();
	std::cout << "server: " << server->host << std::endl;
	std::cout << "client: " << host << std::endl;

	RouteConfig route = router.resolveRoute(client->server_port, host, path);
	Debug::printRouteConfig(route);

	if (!route.redirect_url.empty())
	{
		std::ostringstream r;
		r << "HTTP/1.1 301 Moved Permanently\r\n"
		  << "Location: " << route.redirect_url << "\r\n"
		  << "Content-Length: 0\r\n"
		  << "Connection: close\r\n\r\n";
		client->write_buf = r.str();
	} else if (!route.allowed_methods.empty() &&
			   std::find(route.allowed_methods.begin(), route.allowed_methods.end(), method) == route.allowed_methods.end() &&
			   !(method == "HEAD" && std::find(route.allowed_methods.begin(), route.allowed_methods.end(), "GET") != route.allowed_methods.end()))
	{
		client->write_buf = ResponseBuilder::makeErrorResponse(405, "Method Not Allowed", server);
	} else if (is_cgi(path, route))
		launchCgi(epfd, fd, ctx, client, server, route);
	else if (method == "GET" || method == "HEAD")
		client->write_buf = StaticFileHandler::handle(method, path, route, server);
	else if (method == "POST")
		client->write_buf = handlePost(client->parser, route, server);
	else if (method == "DELETE")
		client->write_buf = handleDelete(client->parser, route, server);
	else
		client->write_buf = ResponseBuilder::makeErrorResponse(501, "Not Implemented", server);
}

void RequestDispatch::handleReadableClientFd(int epfd,
											 int fd,
											 Client* client,
											 Router& router,
											 std::map<int, cgi_context*>& ctx,
											 std::vector<int>& to_close)
{
	char buf[4096];
	ssize_t n = recv(fd, buf, sizeof(buf), 0);
	if (n <= 0)
	{
		if (n == 0)
			std::cout << Debug::ts() << "Client: " << client->fd << " Peer closed connection" << std::endl;
		to_close.push_back(fd);
		return;
	}
	client->read_buf.append(buf, static_cast<std::size_t>(n));
	client->last_activity = time(NULL);
	bool write_was_empty  = client->write_buf.empty();

	int status = client->parser.RequestParserRead(client->read_buf);
	std::cout << Debug::ts() << "Client: " << client->fd << " Parser Status: " << status << std::endl;
	Debug::printRequestParser(client->parser);
	bool is_incomplete = false;
	if (status == BODY_INCOMPLETE)
	{
		status		  = 200;
		is_incomplete = true;
	}
	if (status != 200)
	{
		Debug::printLog(client->parser.error_detail);
		client->write_buf = ResponseBuilder::makeErrorResponse(status, "Bad Request", NULL);
	} else
	{
		const std::string& host	   = client->parser.getHost();
		const ServerConfig* server = router.findServer(client->server_port, host);
		if (!server)
			client->write_buf = ResponseBuilder::makeErrorResponse(400, "Bad Request", NULL);
		else if (client->parser.getContentLength() > server->client_max_body_size)
		{
			client->write_buf = ResponseBuilder::makeErrorResponse(413, "Request Entity Too Large", server);
			is_incomplete	  = false;
		} else if (is_incomplete)
			return;
		else
			handleRequest(epfd, fd, ctx, client, router, server);
	}

	if (write_was_empty && !client->write_buf.empty())
	{
		struct epoll_event mev;
		mev.events	= EPOLLIN | EPOLLOUT;
		mev.data.fd = fd;
		epoll_ctl(epfd, EPOLL_CTL_MOD, fd, &mev);
	}
}

void RequestDispatch::handleWritableClientFd(int fd, Client* client, std::vector<int>& to_close)
{
	if (client->write_buf.empty())
		return;

	ssize_t n = send(fd, client->write_buf.c_str(), client->write_buf.size(), 0);
	if (n > 0)
		client->write_buf.erase(0, static_cast<std::size_t>(n));

	if (client->write_buf.empty())
		to_close.push_back(fd);
}

void RequestDispatch::handleCgiPipeReady(int epfd,
										 int fd,
										 std::map<int, cgi_context*>& ctx,
										 std::map<int, Client*>& clients)
{
	cgi_context* cgi = ctx[fd];
	if (cgi->fd_stdin == fd)
	{
		ssize_t n = write(fd, cgi->body_buf.c_str(), cgi->body_buf.size());
		if (n > 0)
			cgi->body_buf.erase(0, static_cast<std::size_t>(n));
		if (cgi->body_buf.empty())
		{
			epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
			::close(fd);
			ctx.erase(fd);
			cgi->fd_stdin = -1;
		}
		return;
	}
	char buf[4096];
	ssize_t n = read(fd, buf, sizeof(buf));
	if (n > 0)
		cgi->output.append(buf, static_cast<std::size_t>(n));
	else
	{
		int status;
		waitpid(cgi->pid, &status, 0);

		Client* cgi_client = NULL;
		if (clients.count(cgi->fd_client))
			cgi_client = clients[cgi->fd_client];

		if (cgi_client)
		{
			bool write_was_empty = cgi_client->write_buf.empty();

			if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
			{
				if (!is_valid_cgi_output(cgi->output))
					cgi_client->write_buf = ResponseBuilder::makeErrorResponse(500, "Internal Server Error", cgi->server);
				else
					cgi_client->write_buf = "HTTP/1.1 200 OK\r\n" + cgi->output;
			} else
				cgi_client->write_buf = ResponseBuilder::makeErrorResponse(500, "Internal Server Error", cgi->server);

			if (write_was_empty && !cgi_client->write_buf.empty())
			{
				struct epoll_event mev;
				mev.events	= EPOLLIN | EPOLLOUT;
				mev.data.fd = cgi->fd_client;
				epoll_ctl(epfd, EPOLL_CTL_MOD, cgi->fd_client, &mev);
			}
		}
		if (cgi->fd_stdin != -1)
		{
			epoll_ctl(epfd, EPOLL_CTL_DEL, cgi->fd_stdin, NULL);
			::close(cgi->fd_stdin);
			ctx.erase(cgi->fd_stdin);
		}
		epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
		::close(fd);
		delete cgi;
		ctx.erase(fd);
	}
}
