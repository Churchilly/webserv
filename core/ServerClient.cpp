#include "ServerClient.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

ServerClient::ServerClient() : _fd(-1), _port_configs(NULL), _active_config(NULL)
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
// also init
void ServerClient::reset(int new_fd, const std::vector<const ServerConfig*>* valid_configs)
{
	_active_config = NULL;
	_port_configs = valid_configs;	
	_fd = new_fd;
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

void ServerClient::assignActiveConfig()
{
	if (!_port_configs || _port_configs->empty()) return;

	std::string host_header = _request.getHeader("host");
	std::size_t colon_pos = host_header.find(':');
	if (colon_pos != std::string::npos)
		host_header = host_header.substr(0, colon_pos);
	std::cout << "seeking:" << host_header << std::endl;
	const ServerConfig* default_config = (*_port_configs)[0]; 
	if (!host_header.empty())
	{
		for (std::size_t i = 0; i < _port_configs->size(); ++i)
		{
			const std::vector<std::string>& server_names = (*_port_configs)[i]->getServerNames();
			if (server_names.empty())
				std::cout << "FUCK!" << std::endl;
			for (std::size_t j = 0; j < server_names.size(); ++j)
			{
				std::cout << "current:" << server_names[j] << std::endl;
				if (server_names[j] == host_header)
				{
					_active_config = (*_port_configs)[i];
					return;
				}
			}
		}
	}
	_active_config = default_config;
}

int ServerClient::getFd(void) const { return _fd; }
HTTP::Request& ServerClient::getRequest(void) { return _request; }
HTTP::Response& ServerClient::getResponse(void) { return _response; }
const ServerConfig* ServerClient::getActiveConfig(void) { return _active_config; }
EventContext* ServerClient::getContext(void) { return &_context; }
