#ifndef ROUTECONFIG_HPP
#define ROUTECONFIG_HPP

#include <cstddef>
#include <vector>
#include "../utils/Optional/Optional.hpp"
#include <map>
#include <string>

struct Redirect  {
	int         status;
	std::string url;
};

class RouteConfig 
{
	private:
		std::string		_path;
		
		Optional<std::string>				_alias;
		Optional<std::string>				_upload_store;
		Optional<std::string>				_index;
		Optional<std::size_t>				_clientMaxBodySize;
		Optional<Redirect>					_redirect;
		Optional<std::vector<std::string> >	_allowedMethods;

		bool	_autoindex;
		bool	_upload_enable;

		std::map<std::string, std::string>	_cgi;
	public:
		RouteConfig();
		RouteConfig(const RouteConfig &other);
		RouteConfig &operator=(const RouteConfig &other);

		const std::string&                          getPath() const;
		const Optional<std::string>&                getAlias() const;
		const Optional<std::string>&                getUploadStore() const;
		const Optional<Redirect>&                   getRedirect() const;
		const Optional<std::string>&				getIndex() const;
		const Optional<std::size_t>&				getClientMaxBodySize() const;
		const std::map<std::string, std::string>&	getCgi() const;
		bool                                        getAutoindex() const;
		bool                                        getUploadEnable() const;

		Optional<std::string>                       findCgi(const std::string& extension) const;
		size_t										matchRouteLength(const std::string& uri) const;
		bool                                        isMethodAllowed(const std::string& method) const;

		void	setPath(const std::string& path);
		void	setAlias(const std::string& alias);
		void	addAllowedMethod(const std::string& method);
		void	setAutoindex(bool autoindex);
		void	setUploadEnable(bool uploadEnable);
		void	setUploadStore(const std::string& uploadStore);
		void	setIndex(const std::string& index);
		void	setClientMaxBodySize(std::size_t size);
		void	addCgi(const std::string& extension, const std::string& handler);
		void	setRedirect(const Redirect& redirect);

		~RouteConfig();
};

#endif
