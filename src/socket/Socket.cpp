#include "Socket.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <sstream>
#include <stdexcept>

static std::string intToStr(int n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}

Socket::Socket(const ServerConfig& config)
	: _fd(-1), _port(config.port), _host(config.host)
{
	_fd = ::socket(AF_INET, SOCK_STREAM, 0);
	if (_fd < 0)
		throw std::runtime_error("socket() failed: " + std::string(std::strerror(errno)));
	int opt = 1;
	if (::setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
	{
		::close(_fd);
		throw std::runtime_error("setsockopt(SO_REUSEADDR) failed: " + std::string(std::strerror(errno)));
	}
	if (::fcntl(_fd, F_SETFL, O_NONBLOCK) < 0)
	{
		::close(_fd);
		throw std::runtime_error("fcntl(O_NONBLOCK) failed: " + std::string(std::strerror(errno)));
	}
	std::memset(&_addr, 0, sizeof(_addr));
	_addr.sin_family = AF_INET;
	_addr.sin_port	 = htons(static_cast<uint16_t>(_port));

	if (_host.empty() || _host == "0.0.0.0")
		_addr.sin_addr.s_addr = INADDR_ANY;
	else if (::inet_pton(AF_INET, _host.c_str(), &_addr.sin_addr) <= 0)
	{
		::close(_fd);
		throw std::runtime_error("inet_pton() failed for host '" + _host + "'");
	}
}

Socket::~Socket()
{
	if (_fd >= 0)
		::close(_fd);
}

void Socket::bind()
{
	if (::bind(_fd, reinterpret_cast<struct sockaddr*>(&_addr), sizeof(_addr)) < 0)
		throw std::runtime_error(
			"bind() failed on " + _host + ":" + intToStr(_port) +
			" — " + std::string(std::strerror(errno)));
}

void Socket::listen(int backlog)
{
	if (::listen(_fd, backlog) < 0)
		throw std::runtime_error("listen() failed: " + std::string(std::strerror(errno)));
}
int Socket::accept()
{
	struct sockaddr_in client_addr;
	socklen_t client_len = sizeof(client_addr);

	int client_fd = ::accept(_fd,
							 reinterpret_cast<struct sockaddr*>(&client_addr),
							 &client_len);
	if (client_fd < 0)
		return -1;
	if (::fcntl(client_fd, F_SETFL, O_NONBLOCK) < 0)
	{
		::close(client_fd);
		return -1;
	}
	return client_fd;
}

void Socket::close()
{
	if (_fd >= 0)
	{
		::close(_fd);
		_fd = -1;
	}
}

int Socket::getFd() const { return _fd; }
int Socket::getPort() const { return _port; }
const std::string& Socket::getHost() const { return _host; }
