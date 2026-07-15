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


Server::Server(const Config& config) : _epoll_fd(-1), _config(config) {}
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
                ServerListener* new_listener = new ServerListener(l_it->ipv4, l_it->port);
                new_listener->setupSocket();
                new_listener->addServerConfig(&(*s_it));
                _listeners.push_back(new_listener);
                bound_sockets[key] = new_listener;
            }
            else
            {
                bound_sockets[key]->addServerConfig(&(*s_it));
            }
        }
    }
    return 0;
}

void Server::initWorker()
{
    _epoll_fd = epoll_create(1);
    if (_epoll_fd == -1)
        throw std::runtime_error("Worker epoll_create failed");

    _free_clients.reserve(4096);
    for (int i = 0; i < 4096; ++i)
        _free_clients.push_back(new ServerClient(-1));

    for (size_t i = 0; i < _listeners.size(); ++i)
        addToEpoll(_listeners[i]->getFd(), EPOLLIN | EPOLLEXCLUSIVE, _listeners[i]->getContext());
}

void Server::up()
{
    const int MAX_EVENTS = 1024;
    struct epoll_event events[MAX_EVENTS];

    while (!Signal::checkShutdown())
    {
		if (Signal::checkReopenLogFiles())
		{
			std::cout << "[Worker] Binding to new log files..." << std::endl;
			Logger::reopen();
			Signal::resetReopenLogFiles();
		}
        int n = epoll_wait(_epoll_fd, events, MAX_EVENTS, 1000);
        
        if (n == -1)
        {
            if (errno == EINTR)
                continue;
            else
                throw std::runtime_error("epoll_wait failed"); // this kills the worker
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
				try
				{
					std::cout << "1" << std::endl;
					if (events[i].events & EPOLLIN)
					    handleClientRead(client);
					std::cout << "2" << std::endl;
					if (events[i].events & EPOLLOUT)
					    handleClientWrite(client);
					std::cout << "3" << std::endl;
					if (events[i].events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
					    disconnectClient(client);
				}
				catch(const HTTP::Exception& e)
				{
					Logger::warn("HTTP error: " + e.getCode() + std::string(" ") + e.what());
					ServerListener* listener = static_cast<ServerListener*>(ctx->instance);
					if (client->getResponse().isComplete())
						// TODO after assign config finished change this line down here use the assign conf function!!
						client->getResponse().init(&(client->getRequest()), listener->getServerConfigs()[0]);
					client->getResponse().buildErrorResponse(e.getCode());
					modifyEpoll(client->getFd(), EPOLLOUT, client->getContext());
				}
            }
        }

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
	client->reset(client_fd);
	client->assignConfig(listener->getServerConfigs());
	_clients[client_fd] = client;
	addToEpoll(client_fd, EPOLLIN, client->getContext());
}

void Server::disconnectClient(ServerClient* client)
{
    if (!client) return;

	int fd = client->getFd();
	if (fd != -1)
	{
		removeFromEpoll(fd);
		close(fd);
    }
	_clients.erase(fd);
	client->reset(-1);
	_free_clients.push_back(client);
}

void Server::handleClientRead(ServerClient* client)
{
	if (!client->readData())
	{
		disconnectClient(client);
		return;
	}

	if (client->getRequest().isComplete())
	{
		// TODO: make client->assignConfig();
		client->getResponse().init(&(client->getRequest()), client->getActiveConfig());
		client->getResponse().process();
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
			disconnectClient(client);
		else
		{
			client->resetKeepAlive();
			modifyEpoll(client->getFd(), EPOLLIN, client->getContext());
		}
	}
}
