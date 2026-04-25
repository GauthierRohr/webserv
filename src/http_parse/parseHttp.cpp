#include "RequestParser.hpp"

std::string dechunked(const std::string& body)
{
	std::string result;
	size_t pos = 0;

	while (pos < body.size())
	{
		size_t crlf = body.find("\r\n", pos);
		if (crlf == std::string::npos)
			throw std::runtime_error("Invalid chunked encoding: missing CRLF after size");
		std::string hex_size = body.substr(pos, crlf - pos);
		if (hex_size.empty())
			throw std::runtime_error("Invalid chunked encoding: empty chunk size");
		int chunk_size = static_cast<int>(std::strtoul(hex_size.c_str(), NULL, 16));
		if (chunk_size < 0)
			throw std::runtime_error("Invalid chunked encoding: negative chunk size");
		pos = crlf + 2;
		if (chunk_size == 0)
		{
			if (body.substr(pos, 2) != "\r\n")
				throw std::runtime_error("Invalid chunked encoding: missing final CRLF after last chunk");
			break;
		}
		if (pos + chunk_size > body.size())
			throw std::runtime_error("Invalid chunked encoding: chunk data too short");
		result.append(body, pos, chunk_size);
		pos += chunk_size;
		if (body.substr(pos, 2) != "\r\n")
			throw std::runtime_error("Invalid chunked encoding: missing CRLF after chunk data");
		pos += 2;
	}
	return result;
}

std::string to_lower(std::string s)
{
	for (size_t i = 0; i < s.size(); ++i)
		s[i] = std::tolower(s[i]);
	return (s);
}
