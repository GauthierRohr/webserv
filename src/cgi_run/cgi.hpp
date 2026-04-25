#pragma once

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

#include "http_parse/RequestParser.hpp"
#include "config/ConfigParser.hpp"

#define PATH_MAX 4096

typedef struct cgi_pipe {
	int fdin;
	int fdout;
	int _pid;
} cgi_pipe;

typedef struct cgi_context{
	int fd_client;
	int pid;
	int fd_stdin;          // pipe vers le CGI (body a ecrire)
	std::string body_buf; 
	std::string output;
	time_t start_cgi;
	const ServerConfig* server;
} cgi_context;

class cgi_runner {
	public:
	cgi_runner();
	cgi_runner(const cgi_runner& other);
	~cgi_runner();
	cgi_runner& operator=(const cgi_runner& other);
	//GAUTH CHANGE
	int InitEnv(const RequestParser& r, const RouteConfig& route);
	std::vector<std::string> GetEnv() { return (env); }
	cgi_pipe executeCgi(RequestParser& r);

   private:
	std::vector<std::string> env;
	std::string script_path;
	std::string path;
	//GAUTH CHANGE
	std::string interpreter;
};

//GAUTH CHANGE
bool is_cgi(const std::string& path, const RouteConfig& route);
bool is_valid_cgi_output(const std::string& output);