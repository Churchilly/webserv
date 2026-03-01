/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 16:04:33 by yusudemi          #+#    #+#             */
/*   Updated: 2026/03/02 02:23:19 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#include "Status.hpp"
#include <iostream>
#include <cctype>
#include <algorithm>

using HTTP::Request;
// private

int	Request::parseRequestLine(void)
{
	std::size_t crlf = buffer.find("\r\n", buffer_offset);
	if (crlf == std::string::npos)
		return 1;

	std::size_t line_len = crlf - buffer_offset;
	if (line_len > HTTP::Limits::MAX_REQUEST_LINE)
		throw HTTP::Exception(HTTP::StatusCodes::URI_TOO_LONG);

	if (line_len == 0)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t sp1 = buffer.find(' ', buffer_offset);
	std::size_t sp2 = buffer.find(' ', sp1 + 1);

	if (sp1 == std::string::npos || sp2 == std::string::npos)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	if (sp1 >= crlf || sp2 >= crlf)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t method_len = sp1 - buffer_offset;
	if (method_len == 0 || method_len > HTTP::Limits::MAX_METHOD_LENGTH)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t uri_len = sp2 - sp1 - 1;
	if (uri_len == 0)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t version_len = crlf - sp2 - 1;
	if (version_len == 0)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	method.assign(buffer, buffer_offset, method_len);
	validateMethod();
	uri.assign(buffer, sp1 + 1, uri_len);
	parseURI();
	version.assign(buffer, sp2 + 1, version_len);
	validateVersion();

	buffer_offset = crlf + 2;
	state = PARSE_HEADERS;
	return 0;
}
// can delete the one you dont want XD
void	Request::validateMethod(void)
{
	if (method == "GET" || method == "POST" || method == "DELETE")
		return;
	if (method == "PUT")
		return;
	if (method == "HEAD" || method == "OPTIONS")
		return;
	if (method == "TRACE")
		return;
	throw HTTP::Exception(HTTP::StatusCodes::METHOD_NOT_ALLOWED);
}

void	Request::validateVersion(void)
{
	if (version == "HTTP/1.0" || version == "HTTP/1.1")
		return;

	throw HTTP::Exception(HTTP::StatusCodes::HTTP_VERSION_NOT_SUPPORTED);
}

void	Request::parseURI(void)
{
	std::size_t query_pos = uri.find('?');
	
	if (query_pos == std::string::npos)
	{
		path = uri;
		query = "";
	}
	else
	{
		path = uri.substr(0, query_pos);
		query = uri.substr(query_pos + 1);
	}
	
	if (path.empty() || path[0] != '/')
	{
		if (path.find("http://") == 0 || path.find("https://") == 0)
		{
			std::size_t path_start = path.find('/', 8);
			if (path_start != std::string::npos)
				path = path.substr(path_start);
			else
				path = "/";
		}
		else if (path != "*")
		{
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		}
	}
}

int	Request::parseHeaders(void)
{
	while (true)
	{
		std::size_t line_end_pos = buffer.find("\r\n", buffer_offset);
		if (line_end_pos == std::string::npos)
			return 1;
		
		std::size_t line_length = line_end_pos - buffer_offset;
		if (line_length == 0)
		{
			buffer_offset = line_end_pos + 2;
			state = getNextState();
			return 0;
		}

		if (line_length > HTTP::Limits::MAX_HEADER_LINE)
			throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);
		headers_total_size += line_length + 2;
		if (headers_total_size > HTTP::Limits::MAX_HEADERS_TOTAL)
			throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);
		header_count++;
		if (header_count > HTTP::Limits::MAX_HEADER_COUNT)
			throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);

		std::size_t colon_pos = buffer.find(':', buffer_offset);
		if (colon_pos == std::string::npos
			|| colon_pos >= line_end_pos
			|| colon_pos == buffer_offset)
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		
		std::string name = parseHeaderName(colon_pos);
		parseHeaderValue(name, colon_pos + 1, line_end_pos);
		buffer_offset = line_end_pos + 2;
	}
}

std::string	Request::parseHeaderName(std::size_t colon_pos)
{
	std::string name;

	name.reserve(colon_pos - buffer_offset);
	for (std::size_t i = buffer_offset; i < colon_pos; i++)
	{
		char c = buffer[i];
		
		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
			  (c >= '0' && c <= '9') || 
			  c == '!' || c == '#' || c == '$' || c == '%' || c == '&' ||
			  c == '\'' || c == '*' || c == '+' || c == '-' || c == '.' ||
			  c == '^' || c == '_' || c == '`' || c == '|' || c == '~'))
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		name += std::tolower(c);
	}
	return name;
}

static inline bool isListSyntaxHeader(const std::string& name)
{
	return (name == "accept" || name == "accept-charset" ||
			name == "accept-encoding" || name == "accept-language" ||
			name == "cache-control" || name == "connection" ||
			name == "te" || name == "trailer" || name == "via" ||
			name == "warning" || name == "upgrade");
}

void	Request::parseHeaderValue(const std::string& name, std::size_t value_start, std::size_t value_end)
{
	if (value_end + 2 < buffer.length() 
		&& (buffer[value_end + 2] == ' ' || buffer[value_end + 2] == '\t'))
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
	
	while (value_start < value_end 
		&& (buffer[value_start] == ' ' || buffer[value_start] == '\t'))
		value_start++;
	
	while (value_end > value_start 
		&& (buffer[value_end - 1] == ' ' || buffer[value_end - 1] == '\t'))
		value_end--;
	
	std::string value = buffer.substr(value_start, value_end - value_start);
	
	std::map<std::string, std::string>::iterator existing = headers.find(name);
	
	if (existing != headers.end())
	{
		if (name == "content-length"
			|| name == "transfer-encoding"
			|| name == "host")
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		
		if (isListSyntaxHeader(name))
		{
			existing->second += ", ";
			existing->second += value;
		}
		else
		{
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		}
	}
	else
	{
		headers[name] = value;
	}
}

/*
   A sender MUST NOT send a Content-Length header field in any message
   that contains a Transfer-Encoding header field.

   content-length -> SHOULD

   A server that receives a request message with a transfer coding it
   does not understand SHOULD respond with 501 (Not Implemented).
*/
HTTP::Request::ParseState Request::getNextState(void)
{
	std::map<std::string, std::string>::const_iterator te = headers.find("transfer-encoding");
	std::map<std::string, std::string>::const_iterator cl = headers.find("content-length");
	
	if (te != headers.end() && cl != headers.end())
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
	
	if (te != headers.end())
	{
		if (te->second == "chunked")
			return PARSE_CHUNKED_BODY;
		throw HTTP::Exception(HTTP::StatusCodes::NOT_IMPLEMENTED);
	}
	
	if (cl != headers.end())
	{
		const std::string& len_str = cl->second;
		
		if (len_str.empty())
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		
		for (std::size_t i = 0; i < len_str.length(); i++)
		{
			if (len_str[i] < '0' || len_str[i] > '9')
				throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		}
		
		std::size_t content_length = 0;
		for (std::size_t i = 0; i < len_str.length(); i++)
		{
			content_length = content_length * 10 + (len_str[i] - '0');
			
			if (content_length > HTTP::Limits::MAX_BODY_SIZE)
				throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);
		}
		
		if (content_length != 0)
			return PARSE_BODY;
	}
	
	return DONE;
}

int	Request::parseBody(void)
{
	std::map<std::string, std::string>::const_iterator cl = headers.find("content-length");
	if (cl == headers.end())
	{
		state = DONE;
		return 0;
	}
	
	std::size_t expected = 0;
	for (std::size_t i = 0; i < cl->second.length(); i++)
		expected = expected * 10 + (cl->second[i] - '0');
	
	if (expected == 0)
	{
		body = "";
		state = DONE;
		return 0;
	}
	
	std::size_t have = buffer.length() - buffer_offset;
	if (have < expected)
		return 1;
	
	body.reserve(expected);
	body.assign(buffer, buffer_offset, expected);
	buffer_offset += expected;
	
	state = DONE;
	return 0;
}

int	Request::parseChunkedBody(void)
{
	return 1;
}

// public
Request::Request(void) : state(PARSE_REQUEST_LINE), buffer_offset(0), chunk_size(0), headers_total_size(0), header_count(0) {}
Request::~Request(void) {}

void	Request::parse(const std::string &data)
{
	buffer += data;
	
	std::size_t unparsed_size = buffer.length() - buffer_offset;
	if (unparsed_size > HTTP::Limits::MAX_UNPARSED_BUFFER)
		throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);
	
	if (buffer_offset > HTTP::Limits::BUFFER_CLEANUP_THRESHOLD)
	{
		buffer.erase(0, buffer_offset);
		buffer_offset = 0;
	}
	
	while (state != DONE)
	{
		switch (state)
		{
		case PARSE_REQUEST_LINE:
			if (parseRequestLine())
				return ;
			break;
		case PARSE_HEADERS:
			if (parseHeaders())
				return ;
			break;
		case PARSE_BODY:
			if (parseBody())
				return ;
			break;
		case PARSE_CHUNKED_BODY:
			if (parseChunkedBody())
				return ;
			break;
		case DONE:
			return;
		}
	}
	
	if (state == DONE && buffer_offset > 0)
	{
		buffer.erase(0, buffer_offset);
		buffer_offset = 0;
	}
}

// Getters
const std::string& Request::getMethod(void) const { return method; }

const std::string& Request::getPath(void) const { return path; }

const std::string& Request::getQuery(void) const { return query; }

const std::string& Request::getVersion(void) const { return version; }

const std::string& Request::getHeader(const std::string &key) const
{
	std::map<std::string, std::string>::const_iterator it = headers.find(key);
	if (it != headers.end())
		return it->second;
	
	static const std::string empty;
	return empty;
}
	
const std::string& Request::getBody(void) const { return body; }
	
bool Request::isComplete(void) const { return state == DONE; }
