/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpStatus.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 19:26:49 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/17 19:44:59 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPSTATUS_HPP
# define HTTPSTATUS_HPP

#include <string>
#include <map>

namespace HttpStatus 
{
	const int OK = 200;
	const int CREATED = 201;
	const int NO_CONTENT = 204;

	const int MOVED_PERMANENTLY = 301;
	const int FOUND = 302;

	const int BAD_REQUEST = 400;
	const int FORBIDDEN = 403;
	const int NOT_FOUND = 404;
	const int METHOD_NOT_ALLOWED = 405;
	const int REQUEST_TIMEOUT = 408;
	const int PAYLOAD_TOO_LARGE = 413;
	const int URI_TOO_LONG = 414;
	const int IM_A_TEAPOT = 418;
	const int HEADER_FIELDS_TOO_LARGE = 431;

	const int INTERNAL_ERROR = 500;
	const int NOT_IMPLEMENTED = 501;
	const int BAD_GATEWAY = 502;
	const int SERVICE_UNAVAILABLE = 503;
	const int GATEWAY_TIMEOUT = 504;
	const int HTTP_VERSION_NOT_SUPPORTED = 505;
}

class HttpStatus
{
private:
	static std::map<int, std::string>	_statuses;
	// inits statuses
	static void	_init();
public:
	// returns the reason string based on status uses map
	static std::string	getReason(int code);
};


#endif
