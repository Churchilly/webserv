#include "ServerBuilder.hpp"
#include "RouteBuilder.hpp"
#include "../../utils/Converter/Converter.hpp"

ServerBuilder::ServerBuilder() : _server() {}

ServerBuilder::~ServerBuilder() {}

ServerConfig	ServerBuilder::build(const Directive* directive) {
	const std::vector<Directive*>& children = directive->getChildren();

	for (std::size_t i = 0; i < children.size(); ++i) {
		switch (children[i]->getType()) {
			case Directive::LISTEN:               applyListen(children[i]); break;
			case Directive::CLIENT_MAX_BODY_SIZE: applyClientMaxBodySize(children[i]); break;
			case Directive::ROUTE:                applyRoute(children[i]); break;
			case Directive::ERROR_BLOCK:          applyErrorBlock(children[i]); break;
			default: break;
		}
	}
	return _server;
}

void	ServerBuilder::applyListen(const Directive* directive) {
	const std::string& arg = directive->getArgs()[0];
	std::size_t	delim = arg.find(':');
	Listen	listen;

	listen.ipv4 = arg.substr(0, delim);
	Converter::to(arg.substr(delim + 1), listen.port, Converter::portRange);
	_server.addListen(listen);
}

void	ServerBuilder::applyClientMaxBodySize(const Directive* directive) {
	std::size_t	size = 0;

	Converter::to(directive->getArgs()[0], size, Converter::intRange);
	_server.setClientMaxBodySize(size);
}

void	ServerBuilder::applyRoute(const Directive* directive) {
	_server.addRoute(RouteBuilder().build(directive));
}

void	ServerBuilder::applyErrorBlock(const Directive* directive) {
	const std::vector<Directive*>& statuses = directive->getChildren();

	for (std::size_t i = 0; i < statuses.size(); ++i) {
		const std::vector<std::string>& args = statuses[i]->getArgs();
		const std::string& path = args[args.size() - 1];

		for (std::size_t j = 0; j + 1 < args.size(); ++j) {
			int	code = 0;

			Converter::to(args[j], code, Converter::StatusCodeRange);
			_server.addErrorPage(code, path);
		}
	}
}
