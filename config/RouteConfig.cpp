#include "RouteConfig.hpp"
#include <algorithm>

RouteConfig::RouteConfig() :
	_path(),
	_alias(),
	_upload_store(),
	_index(),
	_clientMaxBodySize(),
	_redirect(),
	_allowedMethods(),
	_autoindex(false),
	_upload_enable(false),
	_cgi() {}

RouteConfig::RouteConfig(const RouteConfig &other) :
	_path(other._path),
	_alias(other._alias),
	_upload_store(other._upload_store),
	_index(other._index),
	_clientMaxBodySize(other._clientMaxBodySize),
	_redirect(other._redirect),
	_allowedMethods(other._allowedMethods),
	_autoindex(other._autoindex),
	_upload_enable(other._upload_enable),
	_cgi(other._cgi) {}

RouteConfig &RouteConfig::operator=(const RouteConfig &other) {
	if (this != &other) {
		_path           = other._path;
		_cgi            = other._cgi;
		_alias          = other._alias;
		_allowedMethods = other._allowedMethods;
		_upload_store   = other._upload_store;
		_index          = other._index;
		_clientMaxBodySize = other._clientMaxBodySize;
		_redirect       = other._redirect;
		_autoindex      = other._autoindex;
		_upload_enable  = other._upload_enable;
	}
	return *this;
}

const	std::string& RouteConfig::getPath() const { return _path; }
const	Optional<std::string>& RouteConfig::getAlias() const { return _alias; }
const	Optional<std::string>& RouteConfig::getUploadStore() const { return _upload_store; }
const	Optional<std::string>& RouteConfig::getIndex() const { return _index; }
const	Optional<std::size_t>& RouteConfig::getClientMaxBodySize() const { return _clientMaxBodySize; }

const	Optional<Redirect>& RouteConfig::getRedirect() const { return _redirect; }

bool	RouteConfig::getAutoindex() const { return _autoindex; }
bool	RouteConfig::getUploadEnable() const { return _upload_enable; }

void	RouteConfig::setPath(const std::string& path) { _path = path; }
void	RouteConfig::setAlias(const std::string& alias) { _alias.set(alias); }
void	RouteConfig::setAutoindex(bool autoindex) { _autoindex = autoindex; }
void	RouteConfig::setUploadEnable(bool uploadEnable) { _upload_enable = uploadEnable; }
void	RouteConfig::setUploadStore(const std::string& uploadStore) { _upload_store.set(uploadStore); }
void	RouteConfig::setIndex(const std::string& index) { _index.set(index); }
void	RouteConfig::setClientMaxBodySize(std::size_t size) { _clientMaxBodySize.set(size); }
void	RouteConfig::setRedirect(const Redirect& redirect) { _redirect.set(redirect); }

void	RouteConfig::addCgi(const std::string& extension, const std::string& handler) { _cgi[extension] = handler; }
void	RouteConfig::addAllowedMethod(const std::string& method) { _allowedMethods.mutate().push_back(method); }

Optional<std::string> RouteConfig::findCgi(const std::string& extension) const {
	std::map<std::string, std::string>::const_iterator it = _cgi.find(extension);

	return (it == _cgi.end()) ? Optional<std::string>() : Optional<std::string>(it->second);
}

size_t RouteConfig::matchRouteLength(const std::string& uri) const
{
	if (uri == _path) return _path.length();
	if (uri.find(_path) == 0)
	{
		if (_path == "/") return 1;
		if (_path[_path.length() - 1] == '/') return _path.length();
		if (uri.length() > _path.length() && uri[_path.length()] == '/') return _path.length();
	}
	return 0;
}

bool	RouteConfig::isMethodAllowed(const std::string& method) const {
	if (!_allowedMethods.has()) {
		return (method == "GET"
			|| method == "POST"
			|| method == "DELETE"
			|| method == "TRACE");
	}
	const std::vector<std::string>& m = _allowedMethods.get();
	
	return std::find(m.begin(), m.end(), method) != m.end();
}

RouteConfig::~RouteConfig() {}
