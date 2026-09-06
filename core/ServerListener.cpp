#include "ServerListener.hpp"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdexcept>

ServerListener::ServerListener(const std::string& ip, int port, const std::vector<const ServerConfig*>& valid_configs)
	: _fd(-1), _ip(ip), _port(port), _valid_configs(valid_configs)
{
	_context.type = SOCKET_LISTENER;
	_context.instance = this;
}

ServerListener::~ServerListener(void)
{
	if (_fd != -1)
	{
		close(_fd);
		_fd = -1;
	}
}

void ServerListener::setupSocket(void)
{
	_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (_fd == -1)
		throw std::runtime_error("socket creation failed");

	int opt = 1;
	if (setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
		throw std::runtime_error("setsockopt SO_REUSEADDR failed");

	int flags = fcntl(_fd, F_GETFL, 0);

	if (flags == -1 || fcntl(_fd, F_SETFL, flags | O_NONBLOCK) == -1)
		throw std::runtime_error("fcntl O_NONBLOCK failed");
	if (fcntl(_fd, F_SETFD, FD_CLOEXEC) == -1)
		throw std::runtime_error("fcntl FD_CLOEXEC failed");

	struct sockaddr_in addr;

	addr.sin_family = AF_INET;
	addr.sin_port = htons(_port);
	addr.sin_addr.s_addr = inet_addr(_ip.c_str());
	if (bind(_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1)
		throw std::runtime_error("bind failed");
	if (listen(_fd, SOMAXCONN) == -1)
		throw std::runtime_error("listen failed");
}

int ServerListener::acceptConnection(struct sockaddr_in* client_addr, socklen_t* client_len) const
{
    int client_fd = accept(_fd, (struct sockaddr*)client_addr, client_len);
    if (client_fd == -1) return -1;

	int flags = fcntl(client_fd, F_GETFL, 0);
	if (flags == -1 || fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1
		|| fcntl(client_fd, F_SETFD, FD_CLOEXEC) == -1)
	{
		close(client_fd);
		return -1;
	}
	return client_fd;
}


int ServerListener::getFd(void) const { return _fd; }
std::string	ServerListener::getHost(void) const { return _ip; }
int	ServerListener::getPort(void) const { return _port; }
EventContext* ServerListener::getContext(void) { return &_context; }
const std::vector<const ServerConfig*>*	ServerListener::getValidConfigs(void) const { return &_valid_configs; }
