/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 16:04:30 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/19 18:28:44 by yusudemi         ###   ########.fr       */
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
*/
# include <string>
# include <map>
# include <cstddef>

namespace HTTP
{
	class Request
	{
	private:
		enum ParseState
		{
			PARSE_REQUEST_LINE,
			PARSE_HEADERS,
			PARSE_BODY,
			DONE
			// ERROR ? or -> throw ? raise HTTPError?
		};
		ParseState	state;
		std::string	buffer;
		std::string	method;
		std::string	uri;
		std::string	path;
		std::string	query;
		std::string	version;
		std::map<std::string, std::string> headers; // make this shit hashmap -> unordered thing need to check
		std::string	body;
		
		std::size_t	chunk_size;

	private:
		Request(const Request &other);
		Request	&operator=(const Request &other);
		
		void	parseRequestLine(void);
		void	parseHeaders(void);
		void	parseBody(void);
		void	parseChunkedBody(void);
		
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
