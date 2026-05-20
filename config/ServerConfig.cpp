#include "ServerConfig.hpp"

ServerConfig::ServerConfig() :
	_listens(),
	_routes(),
	_errorPages(),
	_clientMaxBodySize(100000) {}

ServerConfig::ServerConfig(const ServerConfig& other) :
	_listens(other._listens),
	_routes(other._routes),
	_errorPages(other._errorPages),
	_clientMaxBodySize(other._clientMaxBodySize) {}

ServerConfig& ServerConfig::operator=(const ServerConfig& other) {
	if (this != &other) {
		_listens           = other._listens;
		_routes            = other._routes;
		_errorPages        = other._errorPages;
		_clientMaxBodySize = other._clientMaxBodySize;
	}
	return *this;
}

ServerConfig::~ServerConfig() {}

const std::vector<Listen>& ServerConfig::getListens() const { return _listens; }
const std::vector<RouteConfig>& ServerConfig::getRoutes() const { return _routes; }
const std::map<int, std::string>& ServerConfig::getErrorPages() const { return _errorPages; }
std::size_t ServerConfig::getClientMaxBodySize() const { return _clientMaxBodySize; }

Optional<std::string> ServerConfig::findErrorPage(int status) const {
	std::map<int, std::string>::const_iterator it = _errorPages.find(status);
	return (it == _errorPages.end()) ? Optional<std::string>() : Optional<std::string>(it->second);
}

void	ServerConfig::addListen(const Listen& listen) { _listens.push_back(listen); }
void	ServerConfig::addRoute(const RouteConfig& route) { _routes.push_back(route); }
void	ServerConfig::addErrorPage(int code, const std::string& path) { _errorPages[code] = path; }
void	ServerConfig::setClientMaxBodySize(std::size_t clientMaxBodySize) { _clientMaxBodySize = clientMaxBodySize; }
