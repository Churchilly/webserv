/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Status.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/19 16:29:50 by yusudemi          #+#    #+#             */
/*   Updated: 2026/03/02 02:21:53 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Status.hpp"

using HTTP::Status;

std::map<int, std::string> Status::_statuses;

void Status::initStatuses()
{
	_statuses[HTTP::StatusCodes::OK] = "OK";
	_statuses[HTTP::StatusCodes::CREATED] = "Created";
	_statuses[HTTP::StatusCodes::NO_CONTENT] = "No Content";
	
	_statuses[HTTP::StatusCodes::MOVED_PERMANENTLY] = "Moved Permanently";
	_statuses[HTTP::StatusCodes::FOUND] = "Found";
	
	_statuses[HTTP::StatusCodes::BAD_REQUEST] = "Bad Request";
	_statuses[HTTP::StatusCodes::FORBIDDEN] = "Forbidden";
	_statuses[HTTP::StatusCodes::NOT_FOUND] = "Not Found";
	_statuses[HTTP::StatusCodes::METHOD_NOT_ALLOWED] = "Method Not Allowed";
	_statuses[HTTP::StatusCodes::REQUEST_TIMEOUT] = "Request Timeout";
	_statuses[HTTP::StatusCodes::PAYLOAD_TOO_LARGE] = "Payload Too Large";
	_statuses[HTTP::StatusCodes::URI_TOO_LONG] = "URI Too Long";
	_statuses[HTTP::StatusCodes::IM_A_TEAPOT] = "I'm a teapot";
	_statuses[HTTP::StatusCodes::HEADER_FIELDS_TOO_LARGE] = "Request Header Fields Too Large";
	
	_statuses[HTTP::StatusCodes::INTERNAL_ERROR] = "Internal Server Error";
	_statuses[HTTP::StatusCodes::NOT_IMPLEMENTED] = "Not Implemented";
	_statuses[HTTP::StatusCodes::BAD_GATEWAY] = "Bad Gateway";
	_statuses[HTTP::StatusCodes::SERVICE_UNAVAILABLE] = "Service Unavailable";
	_statuses[HTTP::StatusCodes::GATEWAY_TIMEOUT] = "Gateway Timeout";
	_statuses[HTTP::StatusCodes::HTTP_VERSION_NOT_SUPPORTED] = "HTTP Version Not Supported";
}

std::string Status::getReason(int code)
{
	if (_statuses.empty())
		initStatuses();
	
	std::map<int, std::string>::const_iterator it = _statuses.find(code);
	if (it != _statuses.end())
		return it->second;

	return (_statuses.find(418)->second);
}
