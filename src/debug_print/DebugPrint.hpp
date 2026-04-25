#pragma once

#include <string>

#include "../config/Config.hpp"
#include "../http_parse/RequestParser.hpp"
#include "../socket/Socket.hpp"

class Debug {
   public:
	static void printRouteConfig(const RouteConfig& route);
	static void printServerConfig(const ServerConfig& server);
	static void printRequestParser(const RequestParser& parser);
	static void printSocket(const Socket& socket);
	static void printLog(const std::string& message);
	static std::string isoTime();
	static std::string ts();

   private:
	Debug();
};
