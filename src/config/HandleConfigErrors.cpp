#include "config/HandleConfigErrors.hpp"

static const std::string SERVER_KEYWORDS[] =
	{
		"client_max_body_size",
		"error_page",
		"host",
		"listen",
		"location",
		"port",
		"server_name",
};

static const size_t SERVER_KEYWORDS_COUNT = 7;

static const std::string LOCATION_KEYWORDS[] =
	{
		"allowed_methods",
		"autoindex",
		"cgi_extension",
		"index",
		"return",
		"root",
		"upload_path",
};

static const size_t LOCATION_KEYWORDS_COUNT = 7;

static const std::string VALID_METHODS[] =
	{
		"GET",
		"POST",
		"DELETE"};

static const size_t VALID_METHODS_COUNT = 3;

static const int ALLOWED_ERROR_CODES[] =
	{
		400, 401, 403, 404, 405, 408, 411, 414, 431,
		500, 501, 502, 503, 505};

static const size_t ALLOWED_ERROR_CODES_COUNT = 14;

bool isServerKeyword(const std::string& key)
{
	for (size_t i = 0; i < SERVER_KEYWORDS_COUNT; ++i)
		if (SERVER_KEYWORDS[i] == key)
		{
			return (true);
		}
	return (false);
}

bool isLocationKeyword(const std::string& key)
{
	for (size_t i = 0; i < LOCATION_KEYWORDS_COUNT; ++i)
		if (LOCATION_KEYWORDS[i] == key)
		{
			return (true);
		}
	return (false);
}

bool isValidMethod(const std::string& method)
{
	for (size_t i = 0; i < VALID_METHODS_COUNT; ++i)
		if (VALID_METHODS[i] == method)
		{
			return (true);
		}
	return (false);
}

bool isAllowedErrorCode(int code)
{
	for (size_t i = 0; i < ALLOWED_ERROR_CODES_COUNT; ++i)
		if (ALLOWED_ERROR_CODES[i] == code)
		{
			return (true);
		}
	return (false);
}

bool isAllDigits(const std::string& s)
{
	if (s.empty())
	{
		return (false);
	}
	for (size_t i = 0; i < s.size(); ++i)
		if (!std::isdigit(s[i]))
		{
			return (false);
		}
	return (true);
}
std::string itoaErr(int n)
{
	std::ostringstream oss;
	oss << n;
	return (oss.str());
}

std::string stripComment(const std::string& line)
{
	for (size_t i = 0; i < line.size(); ++i)
		if (line[i] == '#')
			return (line.substr(0, i));
	return (line);
}
size_t parseSizeValidated(const std::string& val,
						  int lineNum)
{
	if (val.empty())
		throw std::runtime_error("Missing value for 'client_max_body_size' at line " + itoaErr(lineNum));

	std::string numPart = val;
	size_t multiplier	= 1;

	if (std::isalpha(val[val.length() - 1]))
	{
		char u = std::toupper(val[val.length() - 1]);
		if (u != 'K' && u != 'M' && u != 'G')
		{
			throw std::runtime_error("Unknown unit in client_max_body_size at line " + itoaErr(lineNum) + " (use K, M or G)");
		}
		if (u == 'K')
		{
			multiplier = 1024;
		} else if (u == 'M')
		{
			multiplier = 1024 * 1024;
		} else if (u == 'G')
		{
			multiplier = 1024 * 1024 * 1024;
		}
		numPart = val.substr(0, val.length() - 1);
	}

	if (!isAllDigits(numPart))
	{
		throw std::runtime_error("Non-numeric value in client_max_body_size at line " + itoaErr(lineNum));
	}

	long raw = std::atol(numPart.c_str());
	if (raw < 0)
	{
		throw std::runtime_error("Negative value in client_max_body_size at line " + itoaErr(lineNum));
	}
	if (raw == 0)
	{
		throw std::runtime_error("client_max_body_size cannot be 0 at line " + itoaErr(lineNum));
	}
	if (static_cast<unsigned long>(raw) > static_cast<size_t>(-1) / multiplier)
		throw std::runtime_error("Value overflow in client_max_body_size at line " + itoaErr(lineNum));

	return (static_cast<size_t>(raw) * multiplier);
}
void validatePort(const std::string& rawPort,
				  int lineNum)
{
	if (!isAllDigits(rawPort))
	{
		throw std::runtime_error("Non-numeric port '" + rawPort + "' at line " + itoaErr(lineNum));
	}

	int port = std::atoi(rawPort.c_str());
	if (port < 1 || port > 65535)
	{
		throw std::runtime_error("Port " + rawPort + " out of range at line " + itoaErr(lineNum) + " (must be 1-65535)");
	}
}
void validateNoDuplicateServer(const std::vector<ServerConfig>& servers,
							   const ServerConfig& newServer,
							   int lineNum)
{
	for (size_t i = 0; i < servers.size(); ++i)
	{
		if (servers[i].port == newServer.port && servers[i].host == newServer.host && servers[i].server_name == newServer.server_name)
		{
			throw std::runtime_error("Duplicate server: port " + itoaErr(newServer.port) + " and host '" + newServer.host + "' already defined (line " + itoaErr(lineNum) + ")");
		}
	}
}
void validateErrorPage(const std::string& rawCode,
					   const std::string& path,
					   int lineNum,
					   const std::map<int, std::string>& existingPages)
{
	if (!isAllDigits(rawCode))
	{
		throw std::runtime_error("Non-numeric HTTP code '" + rawCode + "' in error_page at line " + itoaErr(lineNum));
	}

	int code = std::atoi(rawCode.c_str());
	if (!isAllowedErrorCode(code))
	{
		throw std::runtime_error("HTTP code " + rawCode + " is not a valid error_page code at line " + itoaErr(lineNum) + " (only 4xx/5xx client and server error codes are allowed)");
	}

	if (path.empty())
	{
		throw std::runtime_error("error_page path is empty at line " + itoaErr(lineNum));
	}

	if (existingPages.count(code))
	{
		throw std::runtime_error("error_page for code " + rawCode + " already defined (line " + itoaErr(lineNum) + ")");
	}
}

void validateAutoindex(const std::string& val, int lineNum)
{
	if (val != "on" && val != "off")
	{
		throw std::runtime_error("Invalid autoindex value at line " + itoaErr(lineNum) + " -> expected 'on' or 'off'");
	}
}

void validateAllowedMethods(const std::vector<std::string>& methods,
							const std::string& locationPath,
							int lineNum)
{
	if (methods.empty())
	{
		throw std::runtime_error("'allowed_methods' has no value in location '" + locationPath + "' at line " + itoaErr(lineNum));
	}

	for (size_t i = 0; i < methods.size(); ++i)
		if (!isValidMethod(methods[i]))
		{
			throw std::runtime_error("Invalid HTTP method '" + methods[i] + "' in location '" + locationPath + "' at line " + itoaErr(lineNum) + " (allowed: GET, POST, DELETE)");
		}
}

void errorUnclosedBlock(const std::string& blockName, int lineNum)
{
	throw std::runtime_error("Unclosed '" + blockName + "' block: missing '}' near line " + itoaErr(lineNum));
}
