#ifndef SERVERCLIENT_HPP
# define SERVERCLIENT_HPP

# include <string>
# include <vector>
# include <sys/time.h>
# include "Request.hpp"
# include "ServerConfig.hpp"
# include "Events.hpp"

class ServerClient
{
private:
	int					_fd;
	HTTP::Request		_request;
	std::string			_response_buf;
	std::size_t			_response_sent;
	const ServerConfig*	_active_config; 
	long				_last_activity_time;
	EventContext		_context;

	ServerClient(const ServerClient& other);
	ServerClient& operator=(const ServerClient& other);
public:
	ServerClient(int fd);
	~ServerClient(void);

	void	reset(int new_fd);
	bool	readData(void);   // calls recv()
	bool	writeResponse(void); // calls send()
    
	bool	isTimeout(long current_time, long limit_sec) const;
	void	assignConfig(const std::vector<const ServerConfig*>& server_configs);
	void	updateActivityTime(void);

	int					getFd(void) const;
	EventContext*		getContext(void);
	HTTP::Request&		getRequest(void);
	const std::string&	getResponseBuf(void) const;
	const std::size_t	getResponseSent(void) const;
	void				setResponse(const std::string& response);
};

#endif