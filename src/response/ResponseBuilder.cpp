#include "response/ResponseBuilder.hpp"

#include <iostream>
#include <sstream>

#include "debug_print/DebugPrint.hpp"

std::string ResponseBuilder::makeErrorResponse(int code, const std::string& phrase, const ServerConfig* server)
{
	std::cout << "\nError code: " << code << ' ' << phrase << std::endl;
	if (server)
	{
		std::map<int, std::string>::const_iterator it = server->error_pages.find(code);

		if (it != server->error_pages.end())
		{
			std::string body;
			if (StaticFileHandler::readFile(it->second, body))
			{
				std::ostringstream oss;
				oss << "HTTP/1.1 " << code << " " << phrase << "\r\n"
					<< "Content-Type: text/html\r\n"
					<< "Content-Length: " << body.size() << "\r\n"
					<< "Connection: close\r\n\r\n"
					<< body;
				return oss.str();
			}
		}
	}
	std::ostringstream body;
	body << "<html><body><h1>" << code << " " << phrase << "</h1></body></html>";

	std::ostringstream oss;
	oss << "HTTP/1.1 " << code << " " << phrase << "\r\n"
		<< "Content-Type: text/html\r\n"
		<< "Content-Length: " << body.str().size() << "\r\n"
		<< "Connection: close\r\n\r\n"
		<< body.str();
	return oss.str();
}
