#include "Router.hpp"

Router::Router(const std::vector<ServerConfig>& servers) : _servers(servers) {}

Router::Router(const Router& other) : _servers(other._servers) {}

Router& Router::operator=(const Router& other)
{
	if (this != &other)
		_servers = other._servers;
	return (*this);
}

Router::~Router()
{
}
std::string normalizeUri(std::string uri)
{
	std::string result;
	for (size_t i = 0; i < uri.length(); ++i)
	{
		if (uri[i] == '/' && i > 0 && uri[i - 1] == '/')
			continue;
		result += uri[i];
	}
	return (result);
}
const ServerConfig* Router::findServer(int port, const std::string& host)
{
	std::string hostname = host;
	size_t colon		 = hostname.rfind(':');
	if (colon != std::string::npos)
		hostname = hostname.substr(0, colon);
	for (size_t i = 0; i < _servers.size(); ++i)
	{
		if (_servers[i].port == port && _servers[i].server_name == hostname)
			return (&_servers[i]);
	}
	for (size_t i = 0; i < _servers.size(); ++i)
	{
		if (_servers[i].port == port)
			return (&_servers[i]);
	}
	return (NULL);
}
RouteConfig Router::resolveRoute(int port, const std::string& host, const std::string& uri)
{
	std::string cleanUri	   = normalizeUri(uri);
	const ServerConfig* server = findServer(port, host);
	if (!server)
		return (RouteConfig());

	RouteConfig const* bestMatch = NULL;
	size_t longestMatch			 = 0;

	for (size_t i = 0; i < server->routes.size(); ++i)
	{
		const std::string& path = server->routes[i].path;
		if (cleanUri.compare(0, path.length(), path) == 0)
		{
			if (cleanUri[path.length()] == '/' || cleanUri[path.length()] == '\0' || path == "/")
			{
				if (path.length() >= longestMatch)
				{
					longestMatch = path.length();
					bestMatch	 = &server->routes[i];
				}
			}
		}
	}
	if (bestMatch)
		return (*bestMatch);
	return RouteConfig();
}
