#ifndef SERVERCONFIG_HPP
# define SERVERCONFIG_HPP

#include <vector>
#include <map>
#include <string>
#include "../utils/Optional/Optional.hpp"
#include "RouteConfig.hpp"

struct Listen {
	std::string ipv4;
	size_t      port;
};

class ServerConfig
{
	private:
		std::vector<std::string>				_serverNames;
		std::vector<Listen>						_listens;
		std::vector<RouteConfig>				_routes;
		std::map<int, std::string>				_errorPages;
		std::size_t								_clientMaxBodySize;

	public:
		ServerConfig();
		ServerConfig(const ServerConfig& other);
		ServerConfig& operator=(const ServerConfig& other);
		~ServerConfig();

		const std::vector<std::string>&				getServerNames() const;
		const std::vector<Listen>&					getListens() const;
		const std::vector<RouteConfig>&				getRoutes() const;
		const std::map<int, std::string>&			getErrorPages() const;
		std::size_t									getClientMaxBodySize() const;

		Optional<std::string>						findErrorPage(int status) const;
		const RouteConfig							*matchRoute(const std::string& uri) const;

		/*	Effective body cap for a request: the route's own value when it sets
			one, otherwise the server-wide value. Single source of the fallback
			rule, so the parser and the response path cannot disagree. */
		std::size_t									resolveMaxBodySize(const RouteConfig* route) const;
		std::size_t									resolveMaxBodySize(const std::string& uri) const;

		void	addListen(const Listen& listen);
		void	addRoute(const RouteConfig& route);
		void	addErrorPage(int code, const std::string& path);
		void	addServerName(std::string _name);
		void	setClientMaxBodySize(std::size_t clientMaxBodySize);
};

#endif
