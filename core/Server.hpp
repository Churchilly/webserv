#ifndef SERVER_HPP
# define SERVER_HPP

# include <sys/epoll.h>
# include <string>
# include <vector>
# include <map>
# include "Config.hpp"
# include "ServerListener.hpp"
# include "ServerClient.hpp"

# define MAX_CONNECTIONS 4096
# define CGI_TIMEOUT_SECONDS 60
/*	How long a half-closed connection is given to send its FIN before we stop
	waiting and close anyway. nginx's lingering_timeout is 5 s. */
# define LINGERING_TIMEOUT_SECONDS 5

class Server
{
private:
	const Config&						_config;
	int									_epoll_fd;
	std::vector<ServerListener*>		_listeners;
	std::map<int, ServerClient*>		_clients;
	std::vector<ServerClient*>			_free_clients;
	std::vector<ServerClient*>			_pending_free;

	Server(const Server &other);
	Server &operator=(const Server &other);

	std::string createHostPortKey(const std::string& host, int port);
	void        addToEpoll(int fd, uint32_t events, EventContext* context);
	void        modifyEpoll(int fd, uint32_t events, EventContext* context);
	void        removeFromEpoll(int fd);

	void        handleNewConnection(ServerListener* listener);
	void        handleClientRead(ServerClient* client);
	void        handleClientWrite(ServerClient* client);
	void		handleCgiRead(ServerClient *client);
	void		handleCgiWrite(ServerClient *client);
	void		checkCgiTimeouts(void);
	void		reapCgiChildren(void);
	void		cleanupCgi(ServerClient* client);
	void        disconnectClient(ServerClient* client);
	void		startLingeringClose(ServerClient* client);
	void		handleLingeringClient(ServerClient* client, uint32_t revents);
	void		checkLingeringTimeouts(void);

public:
	Server(const Config& config);
	~Server(void);
    
	// dont even thing to move this func's to contructor or destructor
	int		initSockets(void); // initialize all sockets that server's workers will use 	
	void	initWorker(void);
	void	up(void);
	void	down(void);
	// since we cant use exit() i added an exception 
	class WorkerExitException : public std::exception
	{
		public:
			virtual const char *what() const throw() { return NULL; }
	};
};

#endif