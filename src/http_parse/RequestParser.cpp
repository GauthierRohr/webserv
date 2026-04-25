#include "RequestParser.hpp"

#include "debug_print/DebugPrint.hpp"

RequestParser::RequestParser() : parse_ok(false),
								 code_error(200),
								 content_length_present(false),
								 isChunked(false),
								 content_length(0) {}

RequestParser::RequestParser(const RequestParser& other)
{
	*this = other;
}

RequestParser::~RequestParser() {}

RequestParser& RequestParser::operator=(const RequestParser& other)
{
	if (this != &other)
	{
		parse_ok			   = other.parse_ok;
		code_error			   = other.code_error;
		query				   = other.query;
		target_raw			   = other.target_raw;
		method				   = other.method;
		path				   = other.path;
		headers				   = other.headers;
		http_v				   = other.http_v;
		host				   = other.host;
		content_type		   = other.content_type;
		content_length		   = other.content_length;
		content_length_present = other.content_length_present;
		isChunked			   = other.isChunked;
		body				   = other.body;
		error_detail		   = other.error_detail;
	}
	return *this;
}

static int checkVersion(const std::string& version)
{
	if (version.size() < 8)
		return BAD_REQUEST;
	if (version.compare(0, 5, "HTTP/") != 0)
		return BAD_REQUEST;

	if (version.size() != 8 || version[6] != '.')
		return BAD_REQUEST;
	char major = version[5];
	char minor = version[7];
	if (major < '0' || major > '9' || minor < '0' || minor > '9')
		return BAD_REQUEST;
	if (major != '1' || (minor != '0' && minor != '1'))
		return VERSION_NOT_SUPPORTED;
	return OK;
}

int RequestParser::ExtractRequestLine(std::string& request_line)
{
	size_t sp1 = request_line.find(' ');
	if (sp1 == std::string::npos)
		return (BAD_REQUEST);

	size_t sp2 = request_line.find(' ', sp1 + 1);
	if (sp2 == std::string::npos)
		return (BAD_REQUEST);

	if (sp1 == 0 || sp2 == sp1 + 1 || sp2 + 1 >= request_line.size())
		return (BAD_REQUEST);

	method				= request_line.substr(0, sp1);
	target_raw			= request_line.substr(sp1 + 1, sp2 - (sp1 + 1));
	std::string version = request_line.substr(sp2 + 1);

	code_error = checkVersion(version);
	if (code_error != OK)
		return code_error;
	http_v = version.substr(5, 3);

	size_t i = target_raw.find('?');
	if (i == std::string::npos)
		path = target_raw;
	else
	{
		path  = target_raw.substr(0, i);
		query = target_raw.substr(i + 1);
	}

	if (method == "POST" || method == "DELETE" || method == "GET" || method == "HEAD")
		return OK;
	return (error_detail = "method unknown", BAD_REQUEST);
}

bool is_valid_header_name(const std::string& name)
{
	if (name.empty())
		return false;
	for (size_t i = 0; i < name.size(); ++i)
	{
		char c = name[i];
		if ((c >= 'a' && c <= 'z') ||
			(c >= 'A' && c <= 'Z') ||
			(c >= '0' && c <= '9') ||
			c == '-')
			continue;
		return false;
	}
	return true;
}

std::string trim(const std::string& s)
{
	size_t start = s.find_first_not_of(" \t\r\n");
	if (start == std::string::npos)
		return "";
	size_t end = s.find_last_not_of(" \t\r\n");
	return s.substr(start, end - start + 1);
}

int RequestParser::addHeader(std::string line)
{
	size_t sp1 = line.find(':');
	if (sp1 == std::string::npos)
		return (BAD_REQUEST);
	std::string name  = line.substr(0, sp1);
	std::string value = trim(line.substr(sp1 + 1));
	if (is_valid_header_name(name) == false)
		return (error_detail = "headername", BAD_REQUEST);
	name = to_lower(name);
	if (name == "transfer-encoding" && value.find("chunked") != std::string::npos)
		isChunked = true;
	if (value.empty())
		headers[name].push_back("");
	else
		headers[name].push_back(value);
	return OK;
}
static bool isBlankStr(const std::string& s)
{
	for (size_t i = 0; i < s.size(); ++i)
		if (!std::isspace((unsigned char)s[i]))
			return false;
	return true;
}

int RequestParser::addCache(void)
{
	RequestParser::HeaderMap::const_iterator it = headers.find("host");
	if (it == headers.end() || it->second.size() != 1 || isBlankStr(it->second[0]))
		return (error_detail = "nb host", BAD_REQUEST);
	host = it->second[0];
	it	 = headers.find("content-type");
	if (it != headers.end())
	{
		if (it->second.size() > 1)
			return (error_detail = "nb content-type", BAD_REQUEST);
		content_type = it->second[0];
	}
	it = headers.find("content-length");
	if (it != headers.end())
	{
		if (isChunked)
			return (error_detail = "content-length and transfer-encoding chunked both present", BAD_REQUEST);
		if (it->second.size() > 1)
		{
			for (size_t i = 0; i < it->second.size(); ++i)
				if (it->second[0] != it->second[i])
					return (error_detail = "double ct", BAD_REQUEST);
		}
		char* endp		  = NULL;
		errno			  = 0;
		unsigned long val = std::strtoul(it->second[0].c_str(), &endp, 10);
		if (endp == it->second[0].c_str() || *endp != '\0' || errno == ERANGE)
			return (error_detail = "invalid content-length", BAD_REQUEST);
		content_length		   = val;
		content_length_present = true;
	}
	return OK;
}

int RequestParser::ExtractHeader(std::string& buffer)
{
	size_t pos = 0;
	size_t end = 0;
	std::string line;

	while (true)
	{
		end = buffer.find("\r\n", pos);
		if (end == std::string::npos || pos >= buffer.size())
			break;
		line	   = buffer.substr(pos, end - pos);
		code_error = addHeader(line);
		if (code_error != OK)
			return (code_error);
		pos = end + 2;
	}
	if (pos != buffer.size())
		return (error_detail = "header line", BAD_REQUEST);
	code_error = addCache();
	return code_error;
}

int RequestParser::ExtractBody(std::string& buffer)
{
	if (isChunked)
	{
		try
		{
			body = dechunked(buffer);
		} catch (const std::exception& e)
		{
			return (error_detail = e.what(), BAD_REQUEST);
		}
		return OK;
	}
	if (buffer.size() != content_length)
	{
		return (error_detail = "ct vs bf.size", BAD_REQUEST);
	}

	body = buffer;
	return OK;
}

int RequestParser::RequestParserRead(std::string& buffer)
{
	size_t header_end = buffer.find("\r\n\r\n");
	if (parse_ok == false)
	{
		Debug::printLog("Entering header parsing");
		if (buffer.empty())
		{
			return (error_detail = "buffer empty", BODY_INCOMPLETE);
		}
		size_t request_end = buffer.find("\r\n");
		if (request_end == std::string::npos)
			return (error_detail = "request_end", BODY_INCOMPLETE);
		std::string request_line = buffer.substr(0, request_end);

		if (header_end == std::string::npos)
			return (error_detail = "header_end", BODY_INCOMPLETE);
		std::string head = buffer.substr(request_end + 2, header_end - request_end);

		code_error = ExtractRequestLine(request_line);
		if (code_error != OK)
			return (code_error);

		code_error = ExtractHeader(head);
		if (code_error != OK)
			return (code_error);
		parse_ok = true;
	}
	if (method == "POST")
	{
		Debug::printLog("Entering body parsing");
		std::string rest = buffer.substr(header_end + 4);
		if (!content_length_present && !isChunked)
			return LENGTH_REQUIRED;

		if (!isChunked && rest.size() < content_length)
			return BODY_INCOMPLETE;
		if (isChunked)
		{
			if (rest.find("0\r\n\r\n") == std::string::npos)
				return BODY_INCOMPLETE;
		}
		code_error = ExtractBody(rest);
	}
	return code_error;
}
