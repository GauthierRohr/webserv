#include "DebugPrint.hpp"

#include <ctime>
#include <iostream>
#include <map>
#include <string>
#include <vector>

static const std::string RESET	= "\033[0m";
static const std::string BOLD	= "\033[1m";
static const std::string CYAN	= "\033[36m";
static const std::string YELLOW = "\033[33m";
static const std::string GREEN	= "\033[32m";
static const std::string BLUE	= "\033[34m";

void Debug::printRouteConfig(const RouteConfig& r)
{
	std::cout << CYAN << "  [Route] " << BOLD << r.path << RESET << "\n";
	if (!r.root.empty())
		std::cout << "    root          : " << r.root << "\n";
	if (!r.index.empty())
		std::cout << "    index         : " << r.index << "\n";
	std::cout << "    autoindex     : " << (r.autoindex ? "on" : "off") << "\n";
	if (!r.redirect_url.empty())
		std::cout << "    redirect      : " << r.redirect_url << "\n";
	if (!r.upload_path.empty())
		std::cout << "    upload_path   : " << r.upload_path << "\n";
	if (!r.allowed_methods.empty())
	{
		std::cout << "    methods       :";
		for (size_t i = 0; i < r.allowed_methods.size(); ++i)
			std::cout << " " << r.allowed_methods[i];
		std::cout << "\n";
	}
	if (!r.cgi_extensions.empty())
	{
		std::cout << "    cgi_extensions:";
		for (std::map<std::string, std::string>::const_iterator it = r.cgi_extensions.begin();
			 it != r.cgi_extensions.end(); ++it)
			std::cout << " " << it->first << "->" << it->second;
		std::cout << "\n";
	}
}

void Debug::printServerConfig(const ServerConfig& s)
{
	std::cout << YELLOW << "[Server] " << BOLD << s.host << ":" << s.port << RESET;
	if (!s.server_name.empty())
		std::cout << "  name=" << s.server_name;
	std::cout << "\n";
	std::cout << "  client_max_body_size : " << s.client_max_body_size << " bytes\n";
	if (!s.error_pages.empty())
	{
		std::cout << "  error_pages:\n";
		for (std::map<int, std::string>::const_iterator it = s.error_pages.begin();
			 it != s.error_pages.end(); ++it)
			std::cout << "    " << it->first << " -> " << it->second << "\n";
	}
	std::cout << "  routes (" << s.routes.size() << "):\n";
	for (size_t i = 0; i < s.routes.size(); ++i)
		printRouteConfig(s.routes[i]);
}

void Debug::printSocket(const Socket& s)
{
	std::cout << GREEN << "[Socket]" << RESET
			  << " fd=" << s.getFd()
			  << " host=" << s.getHost()
			  << " port=" << s.getPort() << "\n";
}

void Debug::printRequestParser(const RequestParser& p)
{
	std::cout << BLUE << "[Request]" << RESET << "\n";
	std::cout << "  method  : " << p.getMethod() << "\n";
	std::cout << "  path    : " << p.getPath() << "\n";
	if (!p.getQuery().empty())
		std::cout << "  query   : " << p.getQuery() << "\n";
	std::cout << "  version : " << p.getVersion() << "\n";
	std::cout << "  host    : " << p.getHost() << "\n";
	std::cout << "  status  : " << p.getCodeError() << "\n";
	const RequestParser::HeaderMap& headers = p.getHeaders();
	if (!headers.empty())
	{
		std::cout << "  headers (" << headers.size() << "):\n";
		for (RequestParser::HeaderMap::const_iterator it = headers.begin();
			 it != headers.end(); ++it)
		{
			std::cout << "    " << it->first << ": ";
			for (size_t i = 0; i < it->second.size(); ++i)
			{
				if (i) std::cout << ", ";
				std::cout << it->second[i];
			}
			std::cout << "\n";
		}
	}
	if (p.getContentLength() > 0)
		std::cout << "  content-length : " << p.getContentLength() << "\n";
	if (!p.getcontentType().empty())
		std::cout << "  content-type   : " << p.getcontentType() << "\n";
	if (!p.getBody().empty())
	{
		std::cout << "  body (" << p.getBody().size() << " bytes):\n";
		std::cout << "    " << p.getBody().substr(0, 256);
		if (p.getBody().size() > 256) std::cout << "...";
		std::cout << "\n";
	}
}

std::string Debug::isoTime()
{
	std::time_t t = std::time(NULL);
	std::tm tm;
#if defined(_WIN32) || defined(_WIN64)
	gmtime_s(&tm, &t);
#else
	gmtime_r(&t, &tm);
#endif

	char buf[64];
	if (std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm))
		return std::string(buf);
	return std::string();
}

std::string Debug::ts()
{
	std::string s = BLUE + "[" + Debug::isoTime() + "]" + RESET + " - ";
	return (s);
}

void Debug::printLog(const std::string& message)
{
	std::string ts = Debug::isoTime();
	if (!ts.empty())
		std::cout << ts << " " << message << std::endl;
	else
		std::cout << message << std::endl;
}
