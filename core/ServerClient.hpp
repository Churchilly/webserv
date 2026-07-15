#ifndef SERVERCLIENT_HPP
# define SERVERCLIENT_HPP

# include <string>
# include <vector>
# include <sys/time.h>
# include "Request.hpp"
# include "Response.hpp"
# include "ServerConfig.hpp"
# include "Events.hpp"

class ServerClient
{
private:
	int					_fd;
	HTTP::Request		_request;
	HTTP::Response		_response;
	const ServerConfig*	_active_config;
	// _last_activity_time for session management 
	// i didnt use it i need to think about it.. 
	long				_last_activity_time;
	EventContext		_context;

	ServerClient(const ServerClient& other);
	ServerClient& operator=(const ServerClient& other);
public:
	ServerClient(int fd);
	~ServerClient(void);

	void	reset(int new_fd);
	void	resetKeepAlive();

	bool	readData(void);   // calls recv()
	bool	writeResponse(void); // calls send()
    
	void	assignConfig(const std::vector<const ServerConfig*>& server_configs);

	int					getFd(void) const;
	HTTP::Request&		getRequest(void);
	HTTP::Response&		getResponse(void);
	const ServerConfig*	getActiveConfig(void);
	EventContext*		getContext(void);
};

#endif