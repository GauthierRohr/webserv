#ifndef CONFIGPARSER_HPP
# define CONFIGPARSER_HPP

# include "Config.hpp"
# include <iostream>
# include <fstream>
# include <sstream>
# include <algorithm>

class ConfigParser
{
	public:
		ConfigParser();
		ConfigParser(const ConfigParser &other);
		ConfigParser	&operator=(const ConfigParser &other);
		~ConfigParser();

		std::vector<ServerConfig> parse(const std::string &configPath);

	private:
		void parseServerBlock(std::ifstream &file, std::vector<ServerConfig> &servers, int &lineNum);
		void parseLocationBlock(std::ifstream &file, ServerConfig &currentServer, std::string path, int &lineNum);
		void trim(std::string &s);
		size_t parseSize(std::string s);
};

#endif