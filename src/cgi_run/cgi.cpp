#include "cgi.hpp"

#include "debug_print/DebugPrint.hpp"

cgi_runner::cgi_runner()
{
}
cgi_runner::~cgi_runner() {}
cgi_runner::cgi_runner(const cgi_runner& other) { *this = other; }
cgi_runner& cgi_runner::operator=(const cgi_runner& other)
{
	env = other.env;
	return (*this);
}

bool is_valid_cgi_output(const std::string& output)
{
	size_t sep = output.find("\r\n\r\n");
	if (sep == std::string::npos)
		return false;

	std::string headers_part = output.substr(0, sep);
	bool has_content_type	 = false;
	size_t pos				 = 0;

	while (pos < headers_part.size())
	{
		size_t end = headers_part.find("\r\n", pos);
		if (end == std::string::npos)
			end = headers_part.size();

		std::string line = headers_part.substr(pos, end - pos);
		size_t colon	 = line.find(':');
		if (colon == std::string::npos || colon == 0)
			return false;

		std::string name = line.substr(0, colon);
		if (!is_valid_header_name(name))
		{
			return false;
		}

		if (to_lower(name) == "content-type")
			has_content_type = true;

		pos = (end == headers_part.size()) ? end : end + 2;
	}
	return has_content_type;
}
bool is_cgi(const std::string& path, const RouteConfig& route)
{
	size_t dot = path.rfind('.');
	if (dot == std::string::npos)
		return false;
	std::string ext = path.substr(dot);
	return route.cgi_extensions.count(ext) > 0;
}

bool is_executable(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0)
		return false;
	if (!S_ISREG(st.st_mode))
		return false;
	if (access(path.c_str(), F_OK) != 0)
		return false;
	return true;
}

std::string ul_to_string(unsigned long v)
{
	std::ostringstream oss;
	oss << v;
	return (oss.str());
}
static std::string get_server_root()
{
	char cwd[PATH_MAX];
	getcwd(cwd, sizeof(cwd));
	return std::string(cwd);
}

bool find_srcipt(std::string path, std::string& script_path, std::string& path_info, std::string target)
{
	while (!path.empty())
	{
		if (is_executable(path))
		{
			script_path = path;
			if (path.length() < target.length())
			{
				path_info = target.substr(path.length());
			}
			return (true);
		}
		size_t pos = path.rfind('/');
		if (pos == std::string::npos || pos == 0)
			break;
		path = path.substr(0, pos);
	}
	return (false);
}
int cgi_runner::InitEnv(const RequestParser& r, const RouteConfig& route)
{
	path = get_server_root() + r.getPath();
	env.push_back("REQUEST_METHOD=" + r.getMethod());
	env.push_back("QUERY_STRING=" + r.getQuery());
	env.push_back("CONTENT_TYPE=" + r.getcontentType());
	env.push_back("CONTENT_LENGTH=" + ul_to_string(r.getContentLength()));
	std::string path_info;
	if (!find_srcipt(path, script_path, path_info, path))
		return 404;
	env.push_back("SCRIPT_NAME=" + script_path);
	if (!path_info.empty())
	{
		env.push_back("PATH_INFO=" + path_info);
	}
	path = script_path;
	env.push_back("SCRIPT_FILENAME=" + path);
	env.push_back("SERVER_PROTOCOL=HTTP/1.1");
	env.push_back("GATEWAY_INTERFACE=CGI/1.1");
	size_t dot = script_path.rfind('.');
	if (dot != std::string::npos)
	{
		std::string ext										  = script_path.substr(dot);
		std::map<std::string, std::string>::const_iterator it = route.cgi_extensions.find(ext);
		if (it != route.cgi_extensions.end())
			interpreter = it->second;
	}
	return 200;
}

char** BuildEnvp(std::vector<std::string> env)
{
	char** envp = new char*[env.size() + 1];
	for (size_t i = 0; i < env.size(); i++)
	{
		envp[i] = strdup(env[i].c_str());
		if (!envp[i])
		{
			for (int j = i; j > 0; --j)
				free(envp[j]);
			delete[] envp;
			return (NULL);
		}
	}
	envp[env.size()] = NULL;
	return (envp);
}
std::string findInterpreter(std::string lang)
{
	std::vector<std::string> paths;

	if (lang == ".py")
	{
		paths.push_back("/usr/bin/python3");
		paths.push_back("/usr/local/bin/python3");
		paths.push_back("/usr/bin/python");
	} else if (lang == ".php")
	{
		paths.push_back("/usr/bin/php-cgi");
		paths.push_back("/usr/local/bin/php-cgi");
		paths.push_back("/opt/homebrew/bin/php-cgi");
	} else if (lang == ".sh")
	{
		paths.push_back("/bin/bash");
		paths.push_back("/usr/bin/bash");
		paths.push_back("/bin/sh");
	}
	for (size_t i = 0; i < paths.size(); ++i)
	{
		if (access(paths[i].c_str(), X_OK) == 0)
		{
			return paths[i];
		}
	}
	return "";
}

cgi_pipe cgi_runner::executeCgi(RequestParser& r)
{
	cgi_pipe p;
	(void)r;
	int pipeToCgi[2];
	int pipeFromCgi[2];
	int pid;
	std::string binary = interpreter;

	if (pipe(pipeToCgi) < 0)
		exit(1);
	if (pipe(pipeFromCgi) < 0)
	{
		close(pipeToCgi[0]);
		close(pipeToCgi[1]);
		return p;
	}
	pid = fork();
	if (pid == 0)
	{
		dup2(pipeToCgi[0], STDIN_FILENO);
		dup2(pipeFromCgi[1], STDOUT_FILENO);
		close(pipeToCgi[1]);
		close(pipeToCgi[0]);
		close(pipeFromCgi[1]);
		close(pipeFromCgi[0]);
		size_t slash = path.rfind('/');
		if (slash != std::string::npos)
			chdir(path.substr(0, slash).c_str());
		char** envp	 = BuildEnvp(env);
		char* argv[] = {
			(char*)binary.c_str(),
			(char*)path.c_str(),
			NULL};
		execve(argv[0], argv, envp);
		for (int i = 0; envp[i]; i++)
		{
			free(envp[i]);
		}
		delete[] envp;
		exit(1);
	} else if (pid < 0)
	{
		close(pipeToCgi[1]);
		close(pipeFromCgi[0]);
		close(pipeToCgi[0]);
		close(pipeFromCgi[1]);
		return (p);
	}
	close(pipeToCgi[0]);
	close(pipeFromCgi[1]);
	p.fdout = pipeFromCgi[0];
	p.fdin	= pipeToCgi[1];
	p._pid	= pid;
	return (p);
}
