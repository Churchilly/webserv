#include "ServerClient.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <ctime>
#include <iostream>

ServerClient::ServerClient() : _fd(-1), _port_configs(NULL), _active_config(NULL),
	_last_activity_time(0), _lingering(false)
{
	this->_cgi_context.type = SOCKET_CGI;
	_context.type = SOCKET_CLIENT;
	this->_cgi_context.instance = this;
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
	_lingering = false;
	_active_config = NULL;
	_request.clear();
	_response.clear();
}
// also init
void ServerClient::reset(int new_fd, const std::vector<const ServerConfig*>* valid_configs)
{
	_lingering = false;
	_last_activity_time = 0;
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
	if (bytes_read <= 0) return false;
	_request.parse(buffer, bytes_read);
	return true;
}

bool ServerClient::writeResponse(void)
{
	const std::string &chunk = _response.getNextChunk();
	if (chunk.empty()) return (true);

	ssize_t bytes_sent = send(_fd, chunk.c_str(), chunk.length(), 0);
	if (bytes_sent <= 0) return false;
	_response.updateBytesSent(static_cast<std::size_t>(bytes_sent));
	return true;
}

/*	Half-close: the response is already in the kernel's send buffer, and this
	puts a FIN behind it so the peer sees a complete message. The read side
	stays open on purpose -- closing it now is what sends an RST and destroys
	the response the peer has not read yet. */
void ServerClient::startLingering(void)
{
	if (_fd == -1)
		return;
	::shutdown(_fd, SHUT_WR);
	_lingering = true;
	_last_activity_time = static_cast<long>(time(NULL));
}

bool ServerClient::isLingering(void) const { return _lingering; }

bool ServerClient::lingerExpired(long timeout_seconds) const
{
	return (static_cast<long>(time(NULL)) - _last_activity_time) >= timeout_seconds;
}

/*	One recv per readiness event, straight into the bin. The bytes are the tail
	of a request already answered (a body cut short by 413, say), so parsing
	them would only throw again.

	Returns true once the peer's FIN has been read, which is the only point at
	which close() is guaranteed not to produce an RST. A negative return is not
	distinguishable from "would block" without errno, so it simply leaves the
	client lingering; the deadline in Server::checkLingeringTimeouts is what
	bounds the wait. */
bool ServerClient::drainAndDiscard(void)
{
	char	scratch[8192];

	ssize_t	n = recv(_fd, scratch, sizeof(scratch), 0);
	return (n == 0);
}

void ServerClient::assignActiveConfig()
{
	if (!_port_configs || _port_configs->empty()) return;

	std::string host_header = _request.getHeader("host");
	std::size_t colon_pos = host_header.find(':');
	if (colon_pos != std::string::npos)
		host_header = host_header.substr(0, colon_pos);

	const ServerConfig* default_config = (*_port_configs)[0]; 
	if (!host_header.empty())
	{
		for (std::size_t i = 0; i < _port_configs->size(); ++i)
		{
			const std::vector<std::string>& server_names = (*_port_configs)[i]->getServerNames();
			for (std::size_t j = 0; j < server_names.size(); ++j)
			{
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
EventContext* ServerClient::getCgiContext(void) { return &(this->_cgi_context); }