#include "Server.hpp"
#include "Signal.hpp"
#include "Status.hpp"
#include "Logger.hpp"
#include <iostream>
#include <cerrno>
#include <unistd.h>
#include <stdexcept>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sstream>

Server::Server(const Config& config) : _config(config), _epoll_fd(-1) {}
Server::~Server(void) { down(); }

std::string Server::createHostPortKey(const std::string& host, int port)
{
	std::ostringstream ss;
	ss << host << ":" << port;
	return ss.str();
}

void Server::addToEpoll(int fd, uint32_t events, EventContext* context)
{
	struct epoll_event ev;
	ev.events = events;
	ev.data.ptr = context;

	if (epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) == -1)
		throw std::runtime_error("epoll_ctl ADD failed");
}

void Server::modifyEpoll(int fd, uint32_t events, EventContext* context)
{
	struct epoll_event ev;
	ev.events = events;
	ev.data.ptr = context;

	if (epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) == -1)
		throw std::runtime_error("epoll_ctl MOD failed");
}

void Server::removeFromEpoll(int fd)
{
	struct epoll_event ev;
	epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, &ev);
}

int Server::initSockets()
{
    std::map<std::string, ServerListener*> bound_sockets;
    const std::vector<ServerConfig>& servers = _config.getServers();

    for (std::vector<ServerConfig>::const_iterator s_it = servers.begin(); s_it != servers.end(); ++s_it)
    {
        const std::vector<Listen>& listens = s_it->getListens();
        for (std::vector<Listen>::const_iterator l_it = listens.begin(); l_it != listens.end(); ++l_it)
        {
            std::string key = createHostPortKey(l_it->ipv4, l_it->port);

            if (bound_sockets.find(key) == bound_sockets.end())
            {
				std::vector<const ServerConfig*> valid_for_this_listener;
				for (std::size_t i = 0; i < servers.size(); ++i)
				{
					const std::vector<Listen>& check_listens = servers[i].getListens();
					for (std::size_t k = 0; k < check_listens.size(); ++k)
					{
						if (check_listens[k].ipv4 == l_it->ipv4 && check_listens[k].port == l_it->port)
						{
							valid_for_this_listener.push_back(&servers[i]);
							break;
						}
					}
				}
                ServerListener* new_listener = new ServerListener(l_it->ipv4, l_it->port, valid_for_this_listener);
                new_listener->setupSocket();
                _listeners.push_back(new_listener);
                bound_sockets[key] = new_listener;
            }
        }
    }
    return 0;
}

void Server::initWorker()
{
    _epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (_epoll_fd == -1)
        throw std::runtime_error("Worker epoll_create failed");
    _free_clients.reserve(4096);
    for (int i = 0; i < 4096; ++i)
        _free_clients.push_back(new ServerClient());

    for (size_t i = 0; i < _listeners.size(); ++i)
        addToEpoll(_listeners[i]->getFd(), EPOLLIN | EPOLLEXCLUSIVE, _listeners[i]->getContext());
}

void Server::up()
{
    const int MAX_EVENTS = 1024;
    struct epoll_event events[MAX_EVENTS];

    while (!Signal::checkShutdown())
    {
		int n = epoll_wait(_epoll_fd, events, MAX_EVENTS, 1000);
        
        if (n == -1)
        {
			if (errno == EINTR)
				continue;
			else
				throw std::runtime_error("epoll_wait failed");
        }
        for (int i = 0; i < n; i++)
        {
            EventContext* ctx = static_cast<EventContext*>(events[i].data.ptr);

            if (ctx->type == SOCKET_LISTENER)
            {
                ServerListener* listener = static_cast<ServerListener*>(ctx->instance);
                handleNewConnection(listener);
            }
            else if (ctx->type == SOCKET_CLIENT)
            {
				ServerClient* client = static_cast<ServerClient*>(ctx->instance);
				if (client->isLingering())
				{
					handleLingeringClient(client, events[i].events);
					continue;
				}
				try
				{
					if (events[i].events & EPOLLIN)
					    handleClientRead(client);
					if (events[i].events & EPOLLOUT)
					    handleClientWrite(client);
					if ((events[i].events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
						&& !client->isLingering())
					    disconnectClient(client);
				}
				catch(const HTTP::Exception& e)
				{
					std::stringstream ss;
					ss << "HTTP error: " << e.getCode() << " " << e.what();
					Logger::warn(ss.str());

					if (client->getFd() != -1)
					{
						if (client->getResponse().isComplete())
							client->getResponse().init(&(client->getRequest()), client->getActiveConfig());
						client->getResponse().buildErrorResponse(e.getCode());
						modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
					}
					else
						disconnectClient(client);
				}
            }
			else if (ctx->type == SOCKET_CGI)
			{
				ServerClient *client = static_cast<ServerClient*>(ctx->instance);
				if (events[i].events & EPOLLOUT)
					handleCgiWrite(client);
				if (events[i].events & (EPOLLIN | EPOLLHUP | EPOLLERR | EPOLLRDHUP))
					handleCgiRead(client);
			}
		}

		for (std::vector<ServerClient*>::iterator it = _pending_free.begin(); it != _pending_free.end(); ++it)
			_free_clients.push_back(*it);
		_pending_free.clear();

		checkCgiTimeouts();
		checkLingeringTimeouts();
		reapCgiChildren();
    }
}

void Server::cleanupCgi(ServerClient* client)
{
	HTTP::Response &response = client->getResponse();

	if (!response.isCgiPending() && !response.isCgiReaping())
		return;

	int in_fd = response.getCgiStdinFd();
	int out_fd = response.getCgiStdoutFd();
	if (in_fd != -1)
	{
		removeFromEpoll(in_fd);
		close(in_fd);
	}
	if (out_fd != -1)
	{
		removeFromEpoll(out_fd);
		close(out_fd);
	}
	response.abortCgi();
}

void Server::reapCgiChildren()
{
	for (std::map<int, ServerClient*>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
		ServerClient *client = it->second;
		HTTP::Response &response = client->getResponse();

		if (!response.isCgiReaping())
			continue;
		if (response.isCgiTimedOut(CGI_TIMEOUT_SECONDS))
			response.abortCgi();
		else if (!response.finishCgi())
			continue;
		if (response.isReadyToSend())
			modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
	}
}

void Server::checkCgiTimeouts()
{
	for (std::map<int, ServerClient*>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
		ServerClient *client = it->second;
		HTTP::Response &response = client->getResponse();

		if (!response.isCgiPending() || !response.isCgiTimedOut(CGI_TIMEOUT_SECONDS))
			continue;

		cleanupCgi(client);
		if (response.isReadyToSend())
			modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
	}
}

void Server::down()
{
	for (std::vector<ServerListener*>::iterator it = _listeners.begin(); it != _listeners.end(); ++it)
		delete *it;
	_listeners.clear();
	for (std::vector<ServerClient*>::iterator it = _free_clients.begin(); it != _free_clients.end(); ++it)
		delete *it;
	_free_clients.clear();
	for (std::map<int, ServerClient*>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		delete it->second;
	_clients.clear();

	if (_epoll_fd != -1)
	{
		close(_epoll_fd);
		_epoll_fd = -1;
	}
}

void Server::handleNewConnection(ServerListener* listener)
{
	struct sockaddr_in client_addr;
	socklen_t client_len = sizeof(client_addr);
    
	int client_fd = listener->acceptConnection(&client_addr, &client_len);
	if (client_fd == -1) return;

	if (_free_clients.empty())
	{
		close(client_fd);
		return;
	}

	ServerClient* client = _free_clients.back();
	_free_clients.pop_back();
	client->reset(client_fd, listener->getValidConfigs());
	_clients[client_fd] = client;
	addToEpoll(client_fd, EPOLLIN, client->getContext());
}

void Server::disconnectClient(ServerClient* client)
{
    if (!client || client->getFd() == -1) return;

	cleanupCgi(client);

	int fd = client->getFd();
	removeFromEpoll(fd);
	close(fd);
	_clients.erase(fd);
	client->reset(-1, NULL);
	_pending_free.push_back(client);
}

void Server::handleClientRead(ServerClient* client)
{
	if (client->getResponse().isCgiPending())
		return;
	if (!client->readData())
	{
		disconnectClient(client);
		return;
	}

	if (client->getRequest().needsBodyLimit())
	{
		client->assignActiveConfig();
		client->getRequest().init(
			client->getActiveConfig()->resolveMaxBodySize(client->getRequest().getPath()));
		client->getRequest().resume();
	}

	if (client->getRequest().isComplete())
	{
		client->assignActiveConfig();
		client->getResponse().init(&(client->getRequest()), client->getActiveConfig());
		client->getResponse().process();
		if (client->getResponse().isCgiPending())
		{
			addToEpoll(client->getResponse().getCgiStdoutFd(), EPOLLIN,
				client->getCgiContext());
			addToEpoll(client->getResponse().getCgiStdinFd(), EPOLLOUT,
				client->getCgiContext());
			modifyEpoll(client->getFd(), 0, client->getContext());
			return ;
		}
		if (client->getResponse().isReadyToSend())
			modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
    }
}

void Server::handleClientWrite(ServerClient* client)
{
	if (!client->writeResponse())
	{
		disconnectClient(client);
		return;
	}
	if (client->getResponse().isComplete())
	{
		if (client->getResponse().shouldCloseConnection())
			startLingeringClose(client);
		else
		{
			client->resetKeepAlive();
			modifyEpoll(client->getFd(), EPOLLIN, client->getContext());
		}
	}
}

void Server::startLingeringClose(ServerClient* client)
{
	if (!client || client->getFd() == -1)
		return;

	cleanupCgi(client);
	client->startLingering();
	modifyEpoll(client->getFd(), EPOLLIN | EPOLLRDHUP, client->getContext());
}

void Server::handleLingeringClient(ServerClient* client, uint32_t revents)
{
	if (revents & EPOLLERR)
	{
		disconnectClient(client);
		return;
	}
	if (revents & (EPOLLIN | EPOLLHUP | EPOLLRDHUP))
	{
		if (client->drainAndDiscard())
			disconnectClient(client);
	}
}

void Server::checkLingeringTimeouts(void)
{
	std::vector<ServerClient*> expired;

	for (std::map<int, ServerClient*>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
		if (it->second->isLingering() && it->second->lingerExpired(LINGERING_TIMEOUT_SECONDS))
			expired.push_back(it->second);
	}
	for (std::size_t i = 0; i < expired.size(); ++i)
		disconnectClient(expired[i]);
}

void Server::handleCgiWrite(ServerClient *client)
{
	int fd = client->getResponse().getCgiStdinFd();
	if (fd == -1)
		return ;
	if (client->getResponse().writeCgiBody(fd))
	{
		removeFromEpoll(fd);
		close(fd);
		client->getResponse().clearCgiStdinFd();
	}
}

void Server::handleCgiRead(ServerClient *client)
{
	int fd = client->getResponse().getCgiStdoutFd();
	if (fd == -1)
		return ;
	bool done = client->getResponse().readCgiOutput(fd);
	if (done)
	{
		removeFromEpoll(fd);
		close(fd);
		client->getResponse().clearCgiStdoutFd();
		if (client->getResponse().finishCgi() && client->getResponse().isReadyToSend())
			modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
	}
}
