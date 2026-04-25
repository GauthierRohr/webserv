#pragma once

#include <cstdio>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <cerrno>
#include <cstdlib>

enum StatusCode {
	// 2xx Success
	BODY_INCOMPLETE					= 0,
	OK								= 200,
	// 4xx Client Errors
	BAD_REQUEST						= 400,
	UNAUTHORIZED					= 401,
	FORBIDDEN						= 403,
	NOT_FOUND						= 404,
	METHOD_NOT_ALLOWED				= 405,
	REQUEST_TIMEOUT					= 408,
	LENGTH_REQUIRED					= 411,
	URI_TOO_LONG					= 414,
	REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
	// 5xx Server Errors
	INTERNAL_SERVER_ERROR = 500,
	NOT_IMPLEMENTED		  = 501,
	BAD_GATEWAY			  = 502,
	SERVICE_UNAVAILABLE	  = 503,
	VERSION_NOT_SUPPORTED = 505
};

class RequestParser {
   public:
	typedef std::map<std::string, std::vector<std::string> > HeaderMap;
	RequestParser();
	RequestParser(const RequestParser& other);
	~RequestParser();
	RequestParser& operator=(const RequestParser& other);
	int RequestParserRead(std::string& buffer);
	int ExtractRequestLine(std::string& request_line);
	int ExtractHeader(std::string& buffer);
	int ExtractBody(std::string& buffer);
	int addHeader(std::string line);
	int addCache(void);

	const std::string& getMethod() const { return method; }
	const std::string& getTargetRaw() const { return target_raw; }
	const std::string& getPath() const { return path; }
	const std::string& getQuery() const { return query; }
	const std::string& getVersion() const { return http_v; }
	const std::string& getcontentType() const { return content_type; }
	const unsigned long& getContentLength() const { return (content_length); }
	const std::string& getBody() const { return body; }
	const std::string& getHost() const { return host; }
	int getCodeError() const { return (code_error); }
	void ChangeCodeError(int i) {code_error = i;}
	const std::map<std::string, std::vector<std::string> >& getHeaders() const
	{
		return headers;
	}
	std::string error_detail;
	private:
	bool parse_ok;
	int code_error;
	bool content_length_present;
	bool		isChunked;
	unsigned long content_length;
	std::string query;
	std::string target_raw;
	std::string method;
	std::string path;
	HeaderMap headers;
	std::string http_v;
	std::string host;
	std::string content_type;
	std::string body;
};

bool is_valid_header_name(const std::string& name);
std::string to_lower(std::string s);
std::string dechunked(const std::string& body);
std::string trim(const std::string& s);
