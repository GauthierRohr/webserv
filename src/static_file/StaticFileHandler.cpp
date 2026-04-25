#include "StaticFileHandler.hpp"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <map>
#include <sstream>
#include <string>

#include "response/ResponseBuilder.hpp"

std::string StaticFileHandler::resolvePath(const std::string& uri,
										   const RouteConfig& route)
{
	std::string rel = uri;

	if (route.path != "/" && rel.find(route.path) == 0)
		rel = rel.substr(route.path.length());
	if (rel.empty() || rel[0] != '/')
		rel = "/" + rel;

	std::size_t q = rel.find('?');
	if (q != std::string::npos)
		rel = rel.substr(0, q);

	if (rel.find("../") != std::string::npos || rel.find("/..") == rel.size() - 3)
		return "";

	std::string root = route.root.empty() ? "./www" : route.root;
	if (root.size() > 1 && root[root.size() - 1] == '/')
		root.erase(root.size() - 1);

	return root + rel;
}

std::string StaticFileHandler::getMimeType(const std::string& path)
{
	static std::map<std::string, std::string> types;
	if (types.empty())
	{
		types[".html"] = "text/html";
		types[".htm"]  = "text/html";
		types[".css"]  = "text/css";
		types[".js"]   = "application/javascript";
		types[".json"] = "application/json";
		types[".png"]  = "image/png";
		types[".jpg"]  = "image/jpeg";
		types[".jpeg"] = "image/jpeg";
		types[".gif"]  = "image/gif";
		types[".svg"]  = "image/svg+xml";
		types[".ico"]  = "image/x-icon";
		types[".txt"]  = "text/plain";
		types[".pdf"]  = "application/pdf";
	}
	std::size_t dot = path.rfind('.');
	if (dot != std::string::npos)
	{
		std::map<std::string, std::string>::const_iterator it =
			types.find(path.substr(dot));
		if (it != types.end())
			return it->second;
	}
	return "application/octet-stream";
}

bool StaticFileHandler::readFile(const std::string& path, std::string& body)
{
	int fd = open(path.c_str(), O_RDONLY);
	if (fd < 0)
		return false;

	struct stat st;
	if (fstat(fd, &st) < 0)
	{
		close(fd);
		return false;
	}

	body.resize(static_cast<std::size_t>(st.st_size));
	ssize_t total = 0;
	while (total < st.st_size)
	{
		ssize_t n = read(fd, &body[total],
						 static_cast<std::size_t>(st.st_size - total));
		if (n <= 0)
		{
			close(fd);
			return false;
		}
		total += n;
	}
	close(fd);
	return true;
}

std::string StaticFileHandler::buildResponse(int code,
											 const std::string& phrase,
											 const std::string& contentType,
											 const std::string& body,
											 bool headOnly)
{
	std::ostringstream r;
	r << "HTTP/1.1 " << code << " " << phrase << "\r\n";
	r << "Content-Type: " << contentType << "\r\n";
	r << "Content-Length: " << body.size() << "\r\n";
	r << "Connection: close\r\n";
	r << "\r\n";
	if (!headOnly)
		r << body;
	return r.str();
}

std::string StaticFileHandler::buildAutoindex(const std::string& fsPath,
											  const std::string& uri)
{
	DIR* d = opendir(fsPath.c_str());
	if (!d)
		return "";

	std::ostringstream body;
	body << "<!DOCTYPE html><html><head><title>Index of "
		 << uri << "</title></head><body>\n"
		 << "<h1>Index of " << uri << "</h1><hr><ul>\n";

	struct dirent* entry;
	while ((entry = readdir(d)) != NULL)
	{
		std::string name = entry->d_name;
		if (name == ".")
			continue;
		std::string fullEntry = fsPath + "/" + name;
		struct stat st;
		if (stat(fullEntry.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
			name += "/";
		body << "  <li><a href=\"" << name << "\">" << name << "</a></li>\n";
	}
	closedir(d);
	body << "</ul><hr></body></html>\n";
	return body.str();
}

std::string StaticFileHandler::handle(
	const std::string& method,
	const std::string& uri,
	const RouteConfig& route,
	const ServerConfig* server)
{
	std::string fsPath = resolvePath(uri, route);
	if (fsPath.empty())
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);

	struct stat st;
	if (stat(fsPath.c_str(), &st) != 0)
		return ResponseBuilder::makeErrorResponse(404, "Not Found", server);

	if (S_ISDIR(st.st_mode))
	{
		if (!uri.empty() && uri[uri.size() - 1] != '/')
		{
			std::ostringstream r;
			r << "HTTP/1.1 301 Moved Permanently\r\n"
			  << "Location: " << uri << "/\r\n"
			  << "Content-Length: 0\r\n"
			  << "Connection: close\r\n\r\n";
			return r.str();
		}

		std::string indexName = route.index.empty() ? "index.html" : route.index;
		std::string indexPath = fsPath;
		if (indexPath[indexPath.size() - 1] != '/')
			indexPath += '/';
		indexPath += indexName;

		struct stat ist;
		if (stat(indexPath.c_str(), &ist) == 0 && S_ISREG(ist.st_mode))
		{
			fsPath = indexPath;
			st	   = ist;
		} else if (route.autoindex)
		{
			std::string body = buildAutoindex(fsPath, uri);
			if (body.empty())
				return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);
			return buildResponse(200, "OK", "text/html", body, method == "HEAD");
		} else
			return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);
	}

	if (!S_ISREG(st.st_mode))
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);

	std::string body;
	if (!readFile(fsPath, body))
		return ResponseBuilder::makeErrorResponse(403, "Forbidden", server);

	return buildResponse(200, "OK", getMimeType(fsPath), body, method == "HEAD");
}
