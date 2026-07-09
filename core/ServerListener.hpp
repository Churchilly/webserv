#ifndef SERVERLISTENER_HPP
# define SERVERLISTENER_HPP

# include <string>
# include <vector>
# include <netinet/in.h>
# include "ServerConfig.hpp"
# include "Events.hpp"

class ServerListener
{
private:
    int									_fd;
    std::string							_ip;
    int									_port;
    std::vector<const ServerConfig*>	_server_configs;
    EventContext						_context;

    ServerListener(const ServerListener& other);
    ServerListener& operator=(const ServerListener& other);

public:
	ServerListener(const std::string& ip, int port);
	~ServerListener(void);

	void    setupSocket(void);
	int     acceptConnection(struct sockaddr_in* client_addr, socklen_t* client_len) const;
	void    addServerConfig(const ServerConfig* config);

	// Getter
	int	getFd(void) const;
	std::string	getHost(void) const;
	int	getPort(void) const;
	EventContext*	getContext(void);
	const std::vector<const ServerConfig*>&	getServerConfigs(void) const;
};

#endif
