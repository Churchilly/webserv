#include "Request.hpp"
#include "Status.hpp"
#include <iostream>
#include <cctype>
#include <algorithm>
#include <cstdio>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

using HTTP::Request;

namespace
{
	static inline bool isListSyntaxHeader(const std::string& name)
	{
		return (name == "accept" || name == "accept-charset" ||
				name == "accept-encoding" || name == "accept-language" ||
				name == "cache-control" || name == "connection" ||
				name == "te" || name == "trailer" || name == "via" ||
				name == "warning" || name == "upgrade");
	}

	static bool isTokenChar(char c)
	{
		return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
				(c >= '0' && c <= '9') || c == '!' || c == '#' || c == '$' ||
				c == '%' || c == '&' || c == '\'' || c == '*' || c == '+' ||
				c == '-' || c == '.' || c == '^' || c == '_' || c == '`' ||
				c == '|' || c == '~');
	}
}

// private

std::vector< std::pair<std::string, std::string> >::iterator Request::findHeader(const std::string& key)
{
	for (std::vector< std::pair<std::string, std::string> >::iterator it = headers.begin(); it != headers.end(); ++it)
	{
		if (it->first == key)
			return it;
	}
	return headers.end();
}

void	Request::openBodyFile(void)
{
	if (body_on_disk)
		return;

	char path_template[] = "/tmp/webserv-body-XXXXXX";
	body_fd = mkstemp(path_template);
	if (body_fd == -1)
		throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);

	body_file_path = path_template;
	body_on_disk = true;
	if (!body.empty())
	{
		std::size_t written = 0;
		while (written < body.size())
		{
			ssize_t result = write(body_fd, body.data() + written, body.size() - written);
			if (result < 0)
			{
				if (errno == EINTR)
					continue;
				throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
			}
			written += static_cast<std::size_t>(result);
		}
		body.clear();
	}
}

void	Request::appendBodyData(const char *data, std::size_t size)
{
	if (size == 0)
		return;

	if (body_expected > HTTP::Limits::MAX_BODY_IN_MEMORY)
		openBodyFile();

	if (!body_on_disk)
	{
		body.append(data, size);
	}
	else
	{
		std::size_t written = 0;
		while (written < size)
		{
			ssize_t result = write(body_fd, data + written, size - written);
			if (result < 0)
			{
				if (errno == EINTR)
					continue;
				throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
			}
			written += static_cast<std::size_t>(result);
		}
	}
	body_received += size;
}

void	Request::appendInput(const char *data, std::size_t size)
{
	if (size == 0)
		return;

	HTTP::RequestInputChunk chunk;
	chunk.data.assign(data, data + size);
	chunk.offset = 0;
	input_chunks.push_back(chunk);
	input_size += size;
}

int	Request::consumeInput(std::size_t size)
{
	while (size > 0 && !input_chunks.empty())
	{
		HTTP::RequestInputChunk& chunk = input_chunks.front();
		std::size_t available = chunk.data.size() - chunk.offset;
		std::size_t take = std::min(size, available);

		chunk.offset += take;
		size -= take;
		input_size -= take;
		if (chunk.offset == chunk.data.size())
			input_chunks.pop_front();
	}
	return 0;
}

int	Request::readLine(std::string &line, std::size_t max_length)
{
	std::size_t resume_offset = header_search_offset;
	std::size_t scanned = 0;
	std::size_t line_len = 0;
	bool saw_cr = false;
	std::size_t curr_offset = resume_offset;

	for (std::deque<HTTP::RequestInputChunk>::const_iterator it = input_chunks.begin(); it != input_chunks.end(); ++it)
	{
		std::size_t	available = it->data.size() - it->offset;
		
		if (curr_offset >= available) // jmp to next chunk  
		{
			curr_offset -= available;
			continue;
		}
		for (std::size_t i = it->offset; i < it->data.size(); ++i)
		{

			char c = it->data[i];
			scanned++;
			std::size_t total_scanned = resume_offset + scanned;
			if (saw_cr)
			{
				if (c != '\n')
					throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
				line_len = total_scanned - 2;
				line.clear();
				line.reserve(line_len);
				std::size_t to_extract = line_len;
				for (std::deque<HTTP::RequestInputChunk>::const_iterator copy_it = input_chunks.begin(); copy_it != input_chunks.end() && to_extract > 0; ++copy_it)
				{
					std::size_t available = copy_it->data.size() - copy_it->offset;
					std::size_t take = std::min(available, to_extract);
					line.append(&copy_it->data[copy_it->offset], take);
					to_extract -= take;
				}
				consumeInput(total_scanned);
				header_search_offset = 0;
				return 0;
			}
			if (c == '\r')
			{
				saw_cr = true;
				line_len = total_scanned - 1;
				if (line_len > max_length)
				{
					if (max_length == HTTP::Limits::MAX_REQUEST_LINE)
						throw HTTP::Exception(HTTP::StatusCodes::URI_TOO_LONG);
					throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);
				}
				continue;
			}
			line_len = total_scanned;
			if (line_len > max_length)
			{
				if (max_length == HTTP::Limits::MAX_REQUEST_LINE)
					throw HTTP::Exception(HTTP::StatusCodes::URI_TOO_LONG);
				throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);
			}
		}
		curr_offset = 0;
	}

	header_search_offset = saw_cr ? (resume_offset + scanned - 1) : (resume_offset + scanned);
	return 1;
}

int	Request::parseRequestLine(void)
{
	std::string line;
	if (readLine(line, HTTP::Limits::MAX_REQUEST_LINE))
		return 1;

	if (line.empty())
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t sp1 = line.find(' ');
	std::size_t sp2 = line.rfind(' ');
	if (sp1 == std::string::npos || sp2 == std::string::npos || sp1 == sp2)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	std::size_t method_len = sp1;
	std::size_t uri_len = sp2 - sp1 - 1;
	std::size_t version_len = line.length() - sp2 - 1;
	if (method_len == 0 || method_len > HTTP::Limits::MAX_METHOD_LENGTH || uri_len == 0 || version_len == 0)
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	method = line.substr(0, method_len);
	validateMethod();
	uri = line.substr(sp1 + 1, uri_len);
	parseURI();
	version = line.substr(sp2 + 1, version_len);
	validateVersion();

	state = PARSE_HEADERS;
	return 0;
}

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
	std::size_t fragment_pos = uri.find('#');
	std::string clean_uri = (fragment_pos != std::string::npos) ? uri.substr(0, fragment_pos) : uri;
	std::size_t query_pos = clean_uri.find('?');

	if (query_pos == std::string::npos)
	{
		path = clean_uri;
		query = "";
	}
	else
	{
		path = clean_uri.substr(0, query_pos);
		query = clean_uri.substr(query_pos + 1);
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
		std::string line;
		if (readLine(line, HTTP::Limits::MAX_HEADER_LINE))
			return 1;

		if (line.empty())
		{
			state = getNextState();
			return 0;
		}

		headers_total_size += line.size() + 2;
		if (headers_total_size > HTTP::Limits::MAX_HEADERS_TOTAL)
			throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);
		header_count++;
		if (header_count > HTTP::Limits::MAX_HEADER_COUNT)
			throw HTTP::Exception(HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE);

		std::size_t colon_pos = line.find(':');
		if (colon_pos == std::string::npos || colon_pos == 0)
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

		std::string name = parseHeaderName(line, colon_pos);
		parseHeaderValue(line, name, colon_pos + 1, line.length());
	}
}

std::string	Request::parseHeaderName(const std::string& line, std::size_t colon_pos)
{
	std::string name;

	name.reserve(colon_pos);
	for (std::size_t i = 0; i < colon_pos; i++)
	{
		char c = line[i];
		if (!isTokenChar(c))
			throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);
		name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return name;
}

void	Request::parseHeaderValue(const std::string& line, const std::string& name, std::size_t value_start, std::size_t value_end)
{
	if (value_start > line.size())
		throw HTTP::Exception(HTTP::StatusCodes::BAD_REQUEST);

	while (value_start < value_end && (line[value_start] == ' ' || line[value_start] == '\t'))
		value_start++;
	while (value_end > value_start && (line[value_end - 1] == ' ' || line[value_end - 1] == '\t'))
		value_end--;

	std::string value = line.substr(value_start, value_end - value_start);
	std::vector< std::pair<std::string, std::string> >::iterator existing = findHeader(name);

	if (existing != headers.end())
	{
		if (name == "content-length" || name == "transfer-encoding" || name == "host")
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
		headers.push_back(std::make_pair(name, value));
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
	std::vector< std::pair<std::string, std::string> >::const_iterator te = findHeader("transfer-encoding");
	std::vector< std::pair<std::string, std::string> >::const_iterator cl = findHeader("content-length");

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
		{
			body_expected = content_length;
			body_received = 0;
			body_on_disk = false;
			body.clear();
			if (body_expected <= HTTP::Limits::MAX_BODY_IN_MEMORY)
				body.reserve(body_expected);
			return PARSE_BODY;
		}
	}

	return DONE;
}

int	Request::parseBody(void)
{
	while (body_received < body_expected && !input_chunks.empty())
	{
		HTTP::RequestInputChunk& chunk = input_chunks.front();
		std::size_t available = chunk.data.size() - chunk.offset;
		std::size_t needed = body_expected - body_received;
		std::size_t take = std::min(available, needed);

		appendBodyData(&chunk.data[chunk.offset], take);
		chunk.offset += take;
		input_size -= take;
		if (chunk.offset == chunk.data.size())
			input_chunks.pop_front();
	}

	if (body_received < body_expected)
		return 1;

	state = DONE;
	return 0;
}

int	Request::parseChunkedBody(void)
{
	return 1;
}

// public
Request::Request(void) : state(PARSE_REQUEST_LINE), input_size(0), header_search_offset(0), headers_total_size(0), header_count(0)
{
	headers.reserve(HTTP::Limits::MAX_HEADER_COUNT);
	body.clear();
	body_file_path.clear();
	body_fd = -1;
	body_expected = 0;
	body_received = 0;
	body_on_disk = false;
}

Request::~Request(void)
{
	if (body_fd != -1)
	{
		close(body_fd);
		body_fd = -1;
	}
	if (!body_file_path.empty())
		unlink(body_file_path.c_str());
}

void	Request::parse(const std::string &data)
{
	parse(data.data(), data.size());
}

void	Request::parse(const char *data, std::size_t size)
{
	appendInput(data, size);

	if (state < PARSE_BODY && input_size > HTTP::Limits::MAX_UNPARSED_BUFFER)
		throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);

	while (state != DONE)
	{
		switch (state)
		{
		case PARSE_REQUEST_LINE:
			if (parseRequestLine()) return ;
			break;
		case PARSE_HEADERS:
			if (parseHeaders()) return ;
			break;
		case PARSE_BODY:
			if (parseBody()) return ;
			break;
		case PARSE_CHUNKED_BODY:
			if (parseChunkedBody()) return ;
			break;
		case DONE:
			return;
		}
	}
}

// Getters
const std::string& Request::getMethod(void) const { return method; }

const std::string& Request::getPath(void) const { return path; }

const std::string& Request::getQuery(void) const { return query; }

const std::string& Request::getVersion(void) const { return version; }

const std::string& Request::getHeader(const std::string &key) const
{
	std::vector< std::pair<std::string, std::string> >::const_iterator it;
	for (it = headers.begin(); it != headers.end(); ++it)
	{
		if (it->first == key)
			return it->second;
	}
	static const std::string empty;
	return empty;
}

const std::string& Request::getBody(void) const { return body; }

const std::string& Request::getBodyFilePath(void) const { return body_file_path; }

bool Request::isBodyOnDisk(void) const { return body_on_disk; }

bool Request::isComplete(void) const { return state == DONE; }
