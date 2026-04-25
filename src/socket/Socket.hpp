#pragma once

#include <netinet/in.h>

#include <string>

#include "config/Config.hpp"

class Socket {
   public:
	Socket(const ServerConfig& config);
	~Socket();

	void bind();
	void listen(int backlog = 128);
	int accept();
	void close();

	int getFd() const;
	int getPort() const;
	const std::string& getHost() const;

   private:
	int _fd;
	int _port;
	std::string _host;
	struct sockaddr_in _addr;

	// Non-copyable
	Socket(const Socket&);
	Socket& operator=(const Socket&);
};
