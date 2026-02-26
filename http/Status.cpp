/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Status.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/19 16:29:50 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/22 11:25:26 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Status.hpp"

using HTTP::Status;
using namespace HTTP::StatusCodes;

// need refactor this 
std::unordered_map<int, std::string> Status::_statuses = {
		{StatusCodes::OK, "OK"},
		{StatusCodes::CREATED, "Created"},
		{StatusCodes::NO_CONTENT, "No Content"},

		{StatusCodes::MOVED_PERMANENTLY, "Moved Permanently"},
		{StatusCodes::FOUND, "Found"},

		{StatusCodes::BAD_REQUEST, "Bad Request"},
		{StatusCodes::FORBIDDEN, "Forbidden"},
		{StatusCodes::NOT_FOUND, "Not Found"},
		{StatusCodes::METHOD_NOT_ALLOWED, "Method Not Allowed"},
		{StatusCodes::REQUEST_TIMEOUT, "Request Timeout"},
		{StatusCodes::PAYLOAD_TOO_LARGE, "Payload Too Large"},
		{StatusCodes::URI_TOO_LONG, "URI Too Long"},
		{StatusCodes::IM_A_TEAPOT, "I'm a teapot"},
		{StatusCodes::HEADER_FIELDS_TOO_LARGE, "Request Header Fields Too Large"},

		{StatusCodes::INTERNAL_ERROR, "Internal Server Error"},
		{StatusCodes::NOT_IMPLEMENTED, "Not Implemented"},
		{StatusCodes::BAD_GATEWAY, "Bad Gateway"},
		{StatusCodes::SERVICE_UNAVAILABLE, "Service Unavailable"},
		{StatusCodes::GATEWAY_TIMEOUT, "Gateway Timeout"},
		{StatusCodes::HTTP_VERSION_NOT_SUPPORTED, "HTTP Version Not Supported"}
	};

std::string Status::getReason(int code)
{
	std::unordered_map<int, std::string>::const_iterator it = _statuses.find(code);
	if (it != _statuses.end())
		return it->second;

	return (_statuses.find(418)->second);
}
