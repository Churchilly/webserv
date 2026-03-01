/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 16:04:30 by yusudemi          #+#    #+#             */
/*   Updated: 2026/03/02 02:20:09 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef REQUEST_HPP
# define REQUEST_HPP

// https://datatracker.ietf.org/doc/html/rfc7230#section-3
/*
	need to check states
	chucked data transfer? (7230-section 4)
	https://github.com/nginx/nginx/blob/master/src/http/ngx_http_parse.c -> chucked parser starts line 2201
	
	parsing strategy:
	socket -> read raw data
	lexer -> checks if raw data is meaningful and not too long - if it is go parser - if not go socket
	parser -> parse the data 
	validation -> lexer or parser ?
	http parser syntax standart -> https://datatracker.ietf.org/doc/html/rfc7230
	
	*supported HTTP methods:
		- GET:     Retrieve resource (safe, idempotent)
		- POST:    Submit/create resource (unsafe, non-idempotent)
		- DELETE:  Remove resource (unsafe, idempotent)
		- PUT:     Replace/update resource (unsafe, idempotent) - RESTful completeness
		- HEAD:    Like GET but no body (safe, idempotent) - optimization
		- OPTIONS: Query allowed methods (safe, idempotent) - CORS support
		- TRACE:   Echo request back (safe, idempotent) - educational/demonstration
		           Note: TRACE disabled in production (XST security concern)
	
	*request line:
		-method (must be uppercase & max len 16)
		-request target have 4 form check rfc7230 section 5.3 for info
		-> we will use only origin and absolute form
		- http version HTTP/1.0 & HTTP/1.1
	*header:
		-case-insensitive, no spaces, ascii printable except ':'
		->':' is colon seperator
		-optional whitespace
		-> ends with \r\n
	*body check secton 3.3 (also 4.1 for chunked) 
*/
# include <string>
# include <map>
# include <cstddef>

namespace HTTP
{
	namespace Limits
	{
		const std::size_t MAX_REQUEST_LINE = 8192;			// 8 KB
		const std::size_t MAX_HEADER_COUNT = 100;
		const std::size_t MAX_HEADER_NAME_LENGTH = 256;
		const std::size_t MAX_HEADER_VALUE_LENGTH = 8192;	// 8 KB
		const std::size_t MAX_HEADER_LINE = 8192;			// 8 KB
		const std::size_t MAX_HEADERS_TOTAL = 65536;		// 64 KB
		const std::size_t MAX_BODY_SIZE = 1048576;			// 1 MB
		const std::size_t MAX_UNPARSED_BUFFER = 65536; 		// 64 KB
		const std::size_t MAX_METHOD_LENGTH = 16;
		const std::size_t BUFFER_CLEANUP_THRESHOLD = 4096;	// 4KB
	}

	class Request
	{
	private:
		enum ParseState
		{
			PARSE_REQUEST_LINE,
			PARSE_HEADERS,
			PARSE_BODY,
			PARSE_CHUNKED_BODY,
			DONE
		};
		ParseState	state;
		std::string	buffer;

		std::string	method;
		std::string	uri;
		std::string	path;
		std::string	query;
		std::string	version;
		std::map<std::string, std::string> headers;
		std::string	body;
		
	std::size_t	buffer_offset;
	std::size_t	chunk_size;
	std::size_t	headers_total_size;
	std::size_t	header_count;
		Request(const Request &other);
		Request	&operator=(const Request &other);
		// parse funcs ret 1 if need more data 0 -> complete
		// request line
		int		parseRequestLine(void);
		void	validateMethod(void);
		void	validateVersion(void);
		void	parseURI(void);
		// header
		int			parseHeaders(void);
		std::string	parseHeaderName(std::size_t colon_pos);
		void		parseHeaderValue(const std::string& name, std::size_t value_start, std::size_t value_end);
		ParseState	getNextState(void);
		
		// body
		int	parseBody(void);
		int	parseChunkedBody(void);
		
	public:
		Request(void);
		~Request(void);
		
		void	parse(const std::string &data);
		
		const std::string&	getMethod(void) const;
		const std::string&	getPath(void) const;
		const std::string&	getQuery(void) const;
		const std::string&	getVersion(void) const;
		const std::string&	getHeader(const std::string &key) const;
		const std::string&	getBody(void) const;
		bool				isComplete(void) const;
	};
}

#endif
