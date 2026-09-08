#include "Builder.hpp"
#include "../../utils/Converter/Converter.hpp"
#include <set>

Builder::Builder() {}

Config	Builder::build(Directive *root) {
	Config	config;
	const std::vector<Directive*>& children = root->getChildren();

	for (std::size_t i = 0; i < children.size(); ++i) {
		config.addServer(buildServer(children[i]));
	}
	return config;
}

ServerConfig	Builder::buildServer(const Directive* directive) {
	ServerConfig	server;
	const std::vector<Directive*>& children = directive->getChildren();

	for (std::size_t i = 0; i < children.size(); ++i) {
		switch (children[i]->getType()) {
			case Directive::LISTEN:               applyListen(server, children[i]); break;
			case Directive::CLIENT_MAX_BODY_SIZE: applyClientMaxBodySize(server, children[i]); break;
			case Directive::ERROR_BLOCK:          applyErrorBlock(server, children[i]); break;
			case Directive::ROUTE:                addRoute(server, children[i]); break;
			case Directive::SERVER_NAME:		  applyServerNames(server, children[i]);break;
			default:
				throw BuilderException(
					"unhandled directive '" + Directive::typeName(children[i]->getType()) + "' in server block",
					children[i]->getLine());
		}
	}
	return server;
}

bool	Builder::hasRoute(const ServerConfig& server, const std::string& path) {
	const std::vector<RouteConfig>& routes = server.getRoutes();

	for (std::size_t i = 0; i < routes.size(); ++i) {
		if (routes[i].getPath() == path) {
			return true;
		}
	}
	return false;
}

void	Builder::addRoute(ServerConfig& server, const Directive* directive) {
	RouteConfig	route = buildRoute(directive);

	if (hasRoute(server, route.getPath())) {
		throw BuilderException(
			"duplicate route '" + route.getPath() + "'", directive->getLine());
	}
	server.addRoute(route);
}

RouteConfig	Builder::buildRoute(const Directive* directive) {
	RouteConfig	route;
	const std::string& path = directive->getArgs()[0];

	if (path.empty() || path[0] != '/') {
		throw BuilderException("'route' path must start with '/'", directive->getLine());
	}
	route.setPath(path);

	const std::vector<Directive*>& children = directive->getChildren();
	for (std::size_t i = 0; i < children.size(); ++i) {
		switch (children[i]->getType()) {
			case Directive::ALIAS:         applyAlias(route, children[i]); break;
			case Directive::INDEX:         applyIndex(route, children[i]); break;
			case Directive::AUTOINDEX:     applyAutoindex(route, children[i]); break;
			case Directive::ALLOW_METHODS: applyAllowMethods(route, children[i]); break;
			case Directive::REDIRECT:      applyRedirect(route, children[i]); break;
			case Directive::CGI_PASS:      applyCgiPass(route, children[i]); break;
			case Directive::UPLOAD_ENABLE: applyUploadEnable(route, children[i]); break;
			case Directive::UPLOAD_STORE:  applyUploadStore(route, children[i]); break;
			case Directive::CLIENT_MAX_BODY_SIZE: applyClientMaxBodySize(route, children[i]); break;
			default:
				throw BuilderException(
					"unhandled directive '" + Directive::typeName(children[i]->getType()) + "' in route block",
					children[i]->getLine());
		}
	}

	if (route.getUploadEnable() && !route.getUploadStore().has()) {
		throw BuilderException(
			"'upload_enable on' requires 'upload_store'", directive->getLine());
	}
	return route;
}

bool	Builder::isValidIPv4(const std::string& str) {
	size_t count = 0;

	for  (size_t index = 0, dot = 0; dot != std::string::npos; index = dot + 1) {
		dot	= str.find('.', index);
		const std::string& octet = str.substr(index, dot - index);

		int out;
		if (!Converter::isAllNum(octet) || !Converter::to<int>(octet, out, Converter::ubyteRange)) {
			return false;
		}
		count++;
	}
	return count == 4;
}

bool	Builder::toOnOff(const Directive* directive) {
	const std::string& arg = directive->getArgs()[0];

	if (arg != "on" && arg != "off") {
		throw BuilderException(
			"'" + Directive::typeName(directive->getType()) + "' expected 'on' or 'off'",
			directive->getLine());
	}

	return arg == "on";
}

void	Builder::applyListen(ServerConfig& server, const Directive* directive) {
	const std::string& arg = directive->getArgs()[0];

	if (arg.empty()) {
		throw BuilderException("'listen' argument cannot be empty", directive->getLine());
	}

	std::size_t delim = arg.find(':');
	if (delim == std::string::npos) {
		throw BuilderException("'listen' missing port", directive->getLine());
	}

	const	std::string &ip = arg.substr(0, delim);
	const	std::string &port = arg.substr(delim + 1);
	if (ip.empty() || port.empty()) {
			throw BuilderException("'listen' missing IP or port", directive->getLine());
	}

	long	portNum = 0;
	if (!Converter::isAllNum(port) || !Converter::to<long>(port, portNum, Converter::portRange)) {
		throw BuilderException("'listen' invalid port (expected 1-65535)", directive->getLine());
	}

	if (!isValidIPv4(ip)) {
		throw BuilderException("'listen' invalid IP address", directive->getLine());
	}

	Listen	listen;
	listen.ipv4 = ip;
	listen.port = portNum;
	server.addListen(listen);
}

void Builder::applyServerNames(ServerConfig& server, const Directive* directive) {
	const std::vector<std::string>&	args = directive->getArgs();

	for (size_t index = 0; index < args.size(); index++) {
		server.addServerName(args[index]);
	}
}

std::size_t	Builder::parseBodySize(const Directive* directive) {
	const std::string& arg = directive->getArgs()[0];
	std::size_t	size = 0;

	if (!Converter::isAllNum(arg) || !Converter::to(arg, size, Converter::bodySizeRange)) {
		throw BuilderException(
			"'client_max_body_size' expects a non-negative byte count", directive->getLine());
	}
	return size;
}

void	Builder::applyClientMaxBodySize(ServerConfig& server, const Directive* directive) {
	server.setClientMaxBodySize(parseBodySize(directive));
}

void	Builder::applyClientMaxBodySize(RouteConfig& route, const Directive* directive) {
	route.setClientMaxBodySize(parseBodySize(directive));
}

void	Builder::applyErrorBlock(ServerConfig& server, const Directive* directive) {
	const std::vector<Directive*>& statuses = directive->getChildren();

	for (std::size_t i = 0; i < statuses.size(); ++i) {
		const std::vector<std::string>& args = statuses[i]->getArgs();
		const std::string& path = args[args.size() - 1];

		if (path.empty()) {
			throw BuilderException(
				"'status' target URL cannot be empty", statuses[i]->getLine());
		}

		for (std::size_t j = 0; j + 1 < args.size(); ++j) {
			int	code = 0;

			if (!Converter::isAllNum(args[j]) || !Converter::to(args[j], code, Converter::StatusCodeRange)) {
				throw BuilderException(
					"'status' expects a valid status code (300-599)", statuses[i]->getLine());
			}
			server.addErrorPage(code, path);
		}
	}
}

void	Builder::applyAlias(RouteConfig& route, const Directive* directive) {
	const std::string& path = directive->getArgs()[0];

	if (path.empty()) {
		throw BuilderException("'alias' path cannot be empty", directive->getLine());
	}
	route.setAlias(path);
}

void	Builder::applyIndex(RouteConfig& route, const Directive* directive) {
	const std::string& file = directive->getArgs()[0];

	if (file.empty()) {
		throw BuilderException("'index' file name cannot be empty", directive->getLine());
	}
	route.setIndex(file);
}

void	Builder::applyAutoindex(RouteConfig& route, const Directive* directive) {
	route.setAutoindex(toOnOff(directive));
}

void	Builder::applyAllowMethods(RouteConfig& route, const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	std::set<std::string> allowed;
	allowed.insert("GET");
	allowed.insert("POST");
	allowed.insert("DELETE");
	allowed.insert("TRACE");

	for (size_t index = 0; index < args.size(); ++index) {
		if (allowed.find(args[index]) == allowed.end()) {
			throw BuilderException(
			"'allow_methods' expected GET, POST, DELETE or TRACE", directive->getLine());
		}
		route.addAllowedMethod(args[index]);
	}
}

void	Builder::applyRedirect(RouteConfig& route, const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	Redirect	redirect;

	if (!Converter::isAllNum(args[0]) || !Converter::to(args[0], redirect.status, Converter::isRedirectCode)) {
		throw BuilderException(
			"'redirect' expects 301 or 302", directive->getLine());
	}
	if (args[1].empty()) {
		throw BuilderException(
			"'redirect' target URL cannot be empty", directive->getLine());
	}
	redirect.url = args[1];
	route.setRedirect(redirect);
}

void	Builder::applyCgiPass(RouteConfig& route, const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	const std::string& ext = args[0];
	const std::string& path = args[1];

	if (ext.size() < 2 || ext[0] != '.') {
		throw BuilderException(
			"'cgi_pass' extension must start with '.' (e.g. .php)", directive->getLine());
	}
	if (path.empty()) {
		throw BuilderException(
			"'cgi_pass' interpreter path cannot be empty", directive->getLine());
	}
	route.addCgi(ext, path);
}

void	Builder::applyUploadEnable(RouteConfig& route, const Directive* directive) {
	route.setUploadEnable(toOnOff(directive));
}

void	Builder::applyUploadStore(RouteConfig& route, const Directive* directive) {
	const std::string& path = directive->getArgs()[0];

	if (path.empty()) {
		throw BuilderException(
			"'upload_store' path cannot be empty", directive->getLine());
	}
	route.setUploadStore(path);
}

Builder::~Builder() {}
