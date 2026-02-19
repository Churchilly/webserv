/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Request.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 16:04:33 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/19 00:05:32 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Request.hpp"
#include <sstream>
#include <cctype>

using HTTP::Request;

Request::Request(void) : state(PARSE_REQUEST_LINE), chunk_size(0) {}
	Request::~Request(void) {}
	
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
