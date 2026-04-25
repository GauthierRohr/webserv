#pragma once

#include <cctype>	// std::isdigit, std::isalpha, std::toupper
#include <cstdlib>	// std::atoi, std::atoll
#include <map>
#include <sstream>	  // std::ostringstream
#include <stdexcept>  // std::runtime_error
#include <string>
#include <vector>

#include "Config.hpp"

void validatePort(const std::string& rawPort,
				  int lineNum);

void validateNoDuplicateServer(const std::vector<ServerConfig>& servers,
							   const ServerConfig& newServer,
							   int lineNum);

void validateErrorPage(const std::string& rawCode,
					   const std::string& path,
					   int lineNum,
					   const std::map<int, std::string>& existingPages);

void validateAutoindex(const std::string& val,
					   int lineNum);

void validateAllowedMethods(const std::vector<std::string>& methods,
							const std::string& locationPath,
							int lineNum);

void errorUnclosedBlock(const std::string& blockName,
						int lineNum);

// Parsing
bool isAllDigits(const std::string& s);
std::string itoaErr(int n);
std::string stripComment(const std::string& line);
size_t parseSizeValidated(const std::string& val, int lineNum);

// Lists
bool isServerKeyword(const std::string& key);
bool isLocationKeyword(const std::string& key);
bool isValidMethod(const std::string& method);
bool isAllowedErrorCode(int code);
