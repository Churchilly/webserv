#ifndef SERVERLISTENER_HPP
# define SERVERLISTENER_HPP

# include <string>
# include <vector>
# include <netinet/in.h>
# include "Events.hpp"
# include "Config.hpp"

class ServerListener
{
private:
    int				_fd;
    std::string		_ip;
    int				_port;
    EventContext	_context;
	std::vector<const ServerConfig*>	_valid_configs;

    ServerListener(const ServerListener& other);
    ServerListener& operator=(const ServerListener& other);

public:
	ServerListener(const std::string& ip, int port, const std::vector<const ServerConfig*>& valid_configs);
	~ServerListener(void);

	void    setupSocket(void);
	int     acceptConnection(struct sockaddr_in* client_addr, socklen_t* client_len) const;

	// Getter
	int	getFd(void) const;
	std::string	getHost(void) const;
	int	getPort(void) const;
	EventContext*	getContext(void);
	const std::vector<const ServerConfig*>*	getValidConfigs(void) const;
};

#endif
