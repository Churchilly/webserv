#include "ServerClient.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

ServerClient::ServerClient(int fd) : _fd(fd), _active_config(NULL)
{
	_context.type = SOCKET_CLIENT;
	_context.instance = this;
}

ServerClient::~ServerClient(void)
{
	if (_fd != -1)
	{
		close(_fd);
		_fd = -1;
	}
}

void ServerClient::resetKeepAlive()
{
	_active_config = NULL;
	_request.clear();
	_response.clear();
}
void ServerClient::reset(int new_fd)
{
	_fd = new_fd;
	_active_config = NULL;
	_request.clear(); 
	_response.clear(); 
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
	_request.parse(buffer, bytes_read);
	return true;
}

bool ServerClient::writeResponse(void)
{
	const std::string &chunk = _response.getNextChunk();
	if (chunk.empty()) return (true);

	ssize_t bytes_sent = send(_fd, chunk.c_str(), chunk.length(), 0);
	if (bytes_sent <= 0)
	{
		if (bytes_sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
			return true;
		return false;
	}
	_response.updateBytesSent(static_cast<std::size_t>(bytes_sent));
	return true;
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
HTTP::Request& ServerClient::getRequest(void) { return _request; }
HTTP::Response& ServerClient::getResponse(void) { return _response; }
const ServerConfig* ServerClient::getActiveConfig(void) { return _active_config; }
EventContext* ServerClient::getContext(void) { return &_context; }

