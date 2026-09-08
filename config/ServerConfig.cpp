#include "ServerConfig.hpp"

ServerConfig::ServerConfig() :
	_listens(),
	_routes(),
	_errorPages(),
	_clientMaxBodySize(10000000) {}

ServerConfig::ServerConfig(const ServerConfig& other) :
	_serverNames(other._serverNames),
	_listens(other._listens),
	_routes(other._routes),
	_errorPages(other._errorPages),
	_clientMaxBodySize(other._clientMaxBodySize) {}

ServerConfig& ServerConfig::operator=(const ServerConfig& other) {
	if (this != &other) {
		_serverNames       = other._serverNames;
		_listens           = other._listens;
		_routes            = other._routes;
		_errorPages        = other._errorPages;
		_clientMaxBodySize = other._clientMaxBodySize;
	}
	return *this;
}

ServerConfig::~ServerConfig() {}

const std::vector<std::string>& ServerConfig::getServerNames() const { return _serverNames; }
const std::vector<Listen>& ServerConfig::getListens() const { return _listens; }
const std::vector<RouteConfig>& ServerConfig::getRoutes() const { return _routes; }
const std::map<int, std::string>& ServerConfig::getErrorPages() const { return _errorPages; }
std::size_t ServerConfig::getClientMaxBodySize() const { return _clientMaxBodySize; }

Optional<std::string> ServerConfig::findErrorPage(int status) const {
	std::map<int, std::string>::const_iterator it = _errorPages.find(status);
	return (it == _errorPages.end()) ? Optional<std::string>() : Optional<std::string>(it->second);
}
#include <iostream>
const RouteConfig* ServerConfig::matchRoute(const std::string& uri) const 
{
	const RouteConfig* best_match = NULL;
	size_t longest_match_len = 0;
	for (std::vector<RouteConfig>::const_iterator it = _routes.begin(); it != _routes.end(); ++it) 
	{
		size_t match_len = it->matchRouteLength(uri); 
		if (match_len > longest_match_len) 
		{
			longest_match_len = match_len;
			best_match = &(*it);
		}
	}
	return best_match;
}

std::size_t	ServerConfig::resolveMaxBodySize(const RouteConfig* route) const
{
	if (route && route->getClientMaxBodySize().has())
		return route->getClientMaxBodySize().get();
	return _clientMaxBodySize;
}

std::size_t	ServerConfig::resolveMaxBodySize(const std::string& uri) const
{
	return resolveMaxBodySize(matchRoute(uri));
}

void	ServerConfig::addListen(const Listen& listen) { _listens.push_back(listen); }
void	ServerConfig::addRoute(const RouteConfig& route) { _routes.push_back(route); }
void	ServerConfig::addErrorPage(int code, const std::string& path) { _errorPages[code] = path; }
void	ServerConfig::setClientMaxBodySize(std::size_t clientMaxBodySize) { _clientMaxBodySize = clientMaxBodySize; }
void	ServerConfig::addServerName(std::string _name) { _serverNames.push_back(_name);}