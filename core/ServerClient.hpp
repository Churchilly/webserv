#ifndef SERVERCLIENT_HPP
# define SERVERCLIENT_HPP

# include <string>
# include <vector>
# include <sys/time.h>
# include "Request.hpp"
# include "Response.hpp"
# include "Events.hpp"
# include "Config.hpp"

class ServerClient
{
private:
	int						_fd;
	HTTP::Request			_request;
	HTTP::Response			_response;
	const std::vector<const ServerConfig*>*	_port_configs;
	const ServerConfig*		_active_config;
	/*	Deadline for the lingering close below; unused otherwise. */
	long				_last_activity_time;
	/*	Set once the final byte of a Connection: close response is out and the
		socket has been half-closed. The client then exists only to swallow
		whatever the peer is still sending -- see drainAndDiscard(). */
	bool				_lingering;
	EventContext		_context;
	EventContext		_cgi_context;

	ServerClient(const ServerClient& other);
	ServerClient& operator=(const ServerClient& other);
public:
	ServerClient();
	~ServerClient(void);

	void	reset(int new_fd, const std::vector<const ServerConfig*>* valid_configs);
	void	resetKeepAlive();

	bool	readData(void);   // calls recv()
	bool	writeResponse(void); // calls send()
	void	assignActiveConfig();

	void	startLingering(void);
	bool	isLingering(void) const;
	bool	lingerExpired(long timeout_seconds) const;
	bool	drainAndDiscard(void);

	int					getFd(void) const;
	HTTP::Request&		getRequest(void);
	HTTP::Response&		getResponse(void);
	const ServerConfig*	getActiveConfig(void);
	EventContext*		getContext(void);
	EventContext*		getCgiContext(void);
};

#endif
