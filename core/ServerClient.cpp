#include "ServerClient.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

ServerClient::ServerClient(int fd) : _fd(fd), _response_sent(0), _active_config(NULL)
{
	_context.type = SOCKET_CLIENT;
	_context.instance = this;
	updateActivityTime();
}

ServerClient::~ServerClient(void)
{
	if (_fd != -1)
	{
		close(_fd);
		_fd = -1;
	}
}

void ServerClient::reset(int new_fd)
{
	_fd = new_fd;
	_response_buf.clear();
	_response_sent = 0;
	_active_config = NULL;
	_request.clear(); 
	updateActivityTime();
}

// true -> OK
// false -> kill the socket
bool ServerClient::readData(void)
{
	char buffer[8192];
    
	ssize_t bytes_read = recv(_fd, buffer, sizeof(buffer), 0);
	if (bytes_read == 0) return false; 
	else if (bytes_read < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK) return true;
		else return false; 
	}
	updateActivityTime();
	_request.parse(buffer, bytes_read);
	return true;
}

bool ServerClient::writeResponse(void)
{
	if (_response_sent >= _response_buf.length()) return true; 

	ssize_t bytes_sent = send(_fd, _response_buf.c_str() + _response_sent,
				_response_buf.length() - _response_sent, 0);

	if (bytes_sent <= 0)
	{
		if (bytes_sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
			return true;
		return false;
	}
	updateActivityTime();
	_response_sent += static_cast<std::size_t>(bytes_sent);
	return true;
}

void ServerClient::updateActivityTime(void)
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	_last_activity_time = tv.tv_sec;
}

bool ServerClient::isTimeout(long current_time, long limit_sec) const
{
	return (current_time - _last_activity_time) > limit_sec;
}

void ServerClient::assignConfig(const std::vector<const ServerConfig*>& server_configs)
{
	if (server_configs.empty()) return;
	_active_config = server_configs[0];

	std::string host_header = _request.getHeader("host");
	if (host_header.empty()) return; // this is not an error host header not must in http/1.0
	std::size_t colon_pos = host_header.find(':');
	if (colon_pos != std::string::npos)
		host_header = host_header.substr(0, colon_pos);
	// TODO: compare server_name host_header to find correct config
	// if there is no known host dont return error just return (default config)
}

int ServerClient::getFd(void) const { return _fd; }

EventContext* ServerClient::getContext(void) { return (&_context); }

HTTP::Request& ServerClient::getRequest(void) { return _request; }

const std::string& ServerClient::getResponseBuf(void) const { return _response_buf; }

const std::size_t ServerClient::getResponseSent(void) const { return _response_sent; }

void ServerClient::setResponse(const std::string& response)
{
    _response_buf = response;
    _response_sent = 0;
}