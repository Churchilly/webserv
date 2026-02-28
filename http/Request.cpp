/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 16:04:33 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/28 03:46:38 by yusudemi         ###   ########.fr       */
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
	uri.assign(buffer, sp1 + 1, uri_len);
	version.assign(buffer, sp2 + 1, version_len);

	buffer_offset = crlf + 2;
	validateMethod();
	validateVersion();
	parseURI();
	state = PARSE_HEADERS;
	return 0;
}
int	Request::parseHeaders(void){}
int	Request::parseBody(void){}
int	Request::parseChunkedBody(void){}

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
	
}

// public
Request::Request(void) : state(PARSE_REQUEST_LINE), chunk_size(0), buffer_offset(0) {}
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
	// ...
}
	
const std::string& Request::getBody(void) const { return body; }
	
bool Request::isComplete(void) const { return state == DONE; }
