#ifndef ROUTER_HPP
#define ROUTER_HPP

#include <string>

#include "config/Config.hpp"
#include "http_parse/RequestParser.hpp"

class Router {
   public:
	Router(const std::vector<ServerConfig>& servers);
	Router(const Router& other);
	Router& operator=(const Router& other);
	~Router();

	// Best config for a request
	RouteConfig resolveRoute(int port, const std::string& host, const std::string& uri);
	const ServerConfig* findServer(int port, const std::string& host);

   private:
	std::vector<ServerConfig> _servers;
};

#endif