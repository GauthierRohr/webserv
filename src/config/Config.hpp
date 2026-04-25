#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <string>
# include <vector>
# include <map>

struct RouteConfig
{
	std::string path;
	std::string root;
	std::string index;
	bool autoindex;
	std::string redirect_url;
	std::string upload_path;
	std::vector<std::string> allowed_methods;
	std::map<std::string, std::string> cgi_extensions;

	RouteConfig() : autoindex(false) {}
};

struct ServerConfig
{
	int port;
	std::string host;
	std::string server_name;
	size_t client_max_body_size;
	std::map<int, std::string> error_pages;
	std::vector<RouteConfig> routes;

	// Default
	ServerConfig() : port(8080), host("0.0.0.0"), client_max_body_size(1048576) {}
};

#endif