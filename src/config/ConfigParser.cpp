#include "config/ConfigParser.hpp"
#include "config/Config.hpp"
#include "config/HandleConfigErrors.hpp"

ConfigParser::ConfigParser() {}

ConfigParser::ConfigParser(const ConfigParser &other) { (void)other; }

ConfigParser &ConfigParser::operator=(const ConfigParser &other)
{
	(void)other;
	return (*this);
}

ConfigParser::~ConfigParser() {}

std::vector<ServerConfig> ConfigParser::parse(const std::string &configPath)
{
	std::ifstream			file(configPath.c_str());
	std::vector<ServerConfig>	servers;
	std::string				line;
	int					lineNum = 0;

	if (!file.is_open())
		throw std::runtime_error
			("Couldn't open config file: "
			+ configPath);

	while (std::getline(file, line))
	{
		++lineNum;
		line = stripComment(line);
		trim(line);
		if (line.empty() || line[0] == '#')
			continue;
		if (line.find("server") == 0)
		{
			if (line.find('{') == std::string::npos)
			{
				bool		foundBrace = false;
				std::string	next;

				while (std::getline(file, next))
				{
					++lineNum;
					next = stripComment(next);
					trim(next);
					if (next.empty())
						continue;
					if (next == "{")
					{
						foundBrace = true;
						break;
					}
					else
						throw std::runtime_error
							("Expected '{' after 'server' (line "
							+ itoaErr(lineNum)
							+ ")");
				}
				if (!foundBrace)
					errorUnclosedBlock("server", lineNum);
			}
			parseServerBlock(file, servers, lineNum);
		}
	}
	return (servers);
}

void ConfigParser::parseServerBlock(std::ifstream &file, std::vector<ServerConfig> &servers, int &lineNum)
{
	ServerConfig	newServer;
	std::string		line;
	bool			closed		= false;
	bool			hasListen	= false;

	while (std::getline(file, line))
	{
		++lineNum;
		line = stripComment(line);
		trim(line);
		if (!line.empty() && line[0] == '}')
		{
			closed = true;
			break;
		}
		if (line.empty())
			continue;

		std::istringstream	iss(line);
		std::string			key;
		iss >> key;

		if (!isServerKeyword(key))
		{
			throw std::runtime_error
				("Unknown server directive '"
				+ key
				+ "' at line "
				+ itoaErr(lineNum));
		}

		if (key == "listen" || key == "port")
		{
			std::string rawPort;
			iss >> rawPort;
			validatePort(rawPort, lineNum);
			if (hasListen)
				throw std::runtime_error
					("Duplicate 'listen' directive at line "
					+ itoaErr(lineNum));
			hasListen = true;
			newServer.port = std::atoi(rawPort.c_str());
		}
		else if (key == "host")
		{
			if (!(iss >> newServer.host))
				throw std::runtime_error
					("Missing value for 'host' at line "
					+ itoaErr(lineNum));
		}
		else if (key == "server_name")
		{
			if (!(iss >> newServer.server_name))
				throw std::runtime_error
					("Missing value for 'server_name' at line "
					+ itoaErr(lineNum));
		}
		else if (key == "client_max_body_size")
		{
			std::string val;
			iss >> val;
			newServer.client_max_body_size = parseSizeValidated(val, lineNum);
		}
		else if (key == "error_page")
		{
			std::string rawCode, path;
			iss >> rawCode >> path;
			validateErrorPage(rawCode, path, lineNum, newServer.error_pages);
			newServer.error_pages[std::atoi(rawCode.c_str())] = path;
		}
		else if (key == "location")
		{
			std::string path;
			if (!(iss >> path))
				throw std::runtime_error
					("Missing path after 'location' at line "
					+ itoaErr(lineNum));

			std::string checkBracket;
			if (!(iss >> checkBracket) || checkBracket != "{")
			{
				bool		foundBrace = false;
				std::string	next;

				while (std::getline(file, next))
				{
					++lineNum;
					next = stripComment(next);
					trim(next);
					if (next.empty())
						continue;
					if (next == "{")
					{
						foundBrace = true;
						break;
					}
					else
						throw std::runtime_error
							("Expected '{' after 'location "
							+ path
							+ "' (line "
							+ itoaErr(lineNum)
							+ ")");
				}
				if (!foundBrace)
					errorUnclosedBlock("location " + path, lineNum);
			}
			parseLocationBlock(file, newServer, path, lineNum);
		}
	}

	if (!closed)
		errorUnclosedBlock("server", lineNum);

	validateNoDuplicateServer(servers, newServer, lineNum);
	servers.push_back(newServer);
}

void ConfigParser::parseLocationBlock(std::ifstream &file, ServerConfig &currentServer, std::string path, int &lineNum)
{
	RouteConfig	route;
	route.path = path;
	std::string	line;
	bool		hasRoot		= false;
	bool		hasReturn	= false;
	bool		closed		= false;

	while (std::getline(file, line))
	{
		++lineNum;
		line = stripComment(line);
		trim(line);
		if (!line.empty() && line[0] == '}')
		{
			closed = true;
			break;
		}
		if (line.empty())
			continue;

		std::istringstream	iss(line);
		std::string			key;
		std::string			val;
		iss >> key;

		if (!isLocationKeyword(key))
		{
			throw std::runtime_error
				("Unknown location directive '"
				+ key
				+ "' in block '"
				+ path
				+ "' at line "
				+ itoaErr(lineNum));
		}

		if (key == "root")
		{
			if (!(iss >> route.root))
				throw std::runtime_error
					("Missing value for 'root' at line "
					+ itoaErr(lineNum));
			hasRoot = true;
		}
		else if (key == "index")
		{
			if (!(iss >> val))
				throw std::runtime_error
					("Missing value for 'index' at line "
					+ itoaErr(lineNum));
			while (iss >> val)
				route.index = val;
		}
		else if (key == "autoindex")
		{
			iss >> val;
			validateAutoindex(val, lineNum);
			route.autoindex = (val == "on");
		}
		else if (key == "allowed_methods")
		{
			while (iss >> val)
				route.allowed_methods.push_back(val);
			validateAllowedMethods(route.allowed_methods, path, lineNum);
		}
		else if (key == "return")
		{
			if (!(iss >> route.redirect_url))
				throw std::runtime_error
					("Missing redirect URL after 'return' at line "
					+ itoaErr(lineNum));
			hasReturn = true;
		}
		else if (key == "upload_path")
		{
			if (!(iss >> route.upload_path))
				throw std::runtime_error
					("Missing path after 'upload_path' at line "
					+ itoaErr(lineNum));
		}
		else if (key == "cgi_extension")
		{
			std::string ext;
			std::string interpreter;

			if (!(iss >> ext) || !(iss >> interpreter))
				throw std::runtime_error
					("cgi_extension requires an extension and an interpreter path at line "
					+ itoaErr(lineNum));
			route.cgi_extensions[ext] = interpreter;
		}
	}

	if (!closed)
		errorUnclosedBlock("location " + path, lineNum);

	if (!hasRoot && !hasReturn)
		throw std::runtime_error
			("location '"
			+ path
			+ "' has no 'root' and no 'return' -> cannot serve any content");

	std::cerr << "DEBUG : ROUTE loaded: path='" << route.path << "' root='" << route.root << "'" << std::endl;
	currentServer.routes.push_back(route);
}

void ConfigParser::trim(std::string &s)
{
	size_t first = s.find_first_not_of(" \t\r\n\v\f");
	if (first == std::string::npos)
	{
		s = "";
		return;
	}
	size_t last = s.find_last_not_of(" \t\r\n\v\f");
	s = s.substr(first, (last - first + 1));
}

size_t ConfigParser::parseSize(std::string s)
{
	size_t	multiplier = 1;
	char	last = s[s.length() - 1];

	if (std::isalpha(last))
	{
		last = std::toupper(last);
		if (last == 'K')
			multiplier = 1024;
		else if (last == 'M')
			multiplier = 1024 * 1024;
		else if (last == 'G')
			multiplier = 1024 * 1024 * 1024;
		s = s.substr(0, s.length() - 1);
	}
	return (static_cast<size_t>(std::atoll(s.c_str()) * multiplier));
}
