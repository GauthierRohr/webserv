#pragma once

#include <string>
#include "static_file/StaticFileHandler.hpp"
/**
 * @brief Builds minimal HTTP response payloads.
 */
class ResponseBuilder {
   public:
	/**
	 * @brief Creates a simple HTML error response.
	 * @param code HTTP status code.
	 * @param phrase HTTP reason phrase.
	 * @return Full HTTP response as a string.
	 */
	static std::string makeErrorResponse(int code, const std::string& phrase,  const ServerConfig* server);
};
