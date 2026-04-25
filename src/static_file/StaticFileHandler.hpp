#pragma once

#include <string>

#include "config/Config.hpp"

class StaticFileHandler {
   public:
	static std::string handle(const std::string& method,
							  const std::string& uri,
							  const RouteConfig& route,
							  const ServerConfig* server);

	static std::string resolvePath(const std::string& uri,
								   const RouteConfig& route);

	static bool readFile(const std::string& path, std::string& body);

   private:
	static std::string getMimeType(const std::string& path);

	static std::string buildResponse(int code,
									 const std::string& phrase,
									 const std::string& contentType,
									 const std::string& body,
									 bool headOnly);

	static std::string buildAutoindex(const std::string& fsPath,
									  const std::string& uri);
};