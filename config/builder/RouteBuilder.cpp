#include "RouteBuilder.hpp"
#include "../../utils/Converter/Converter.hpp"

RouteBuilder::RouteBuilder() : _route() {}

RouteBuilder::~RouteBuilder() {}

RouteConfig	RouteBuilder::build(const Directive* directive) {
	_route.setPath(directive->getArgs()[0]);

	const std::vector<Directive*>& children = directive->getChildren();
	for (std::size_t i = 0; i < children.size(); ++i) {
		switch (children[i]->getType()) {
			case Directive::ALIAS:         applyAlias(children[i]); break;
			case Directive::INDEX:         applyIndex(children[i]); break;
			case Directive::AUTOINDEX:     applyAutoindex(children[i]); break;
			case Directive::ALLOW_METHODS: applyAllowMethods(children[i]); break;
			case Directive::REDIRECT:      applyRedirect(children[i]); break;
			case Directive::CGI_PASS:      applyCgiPass(children[i]); break;
			case Directive::UPLOAD_ENABLE: applyUploadEnable(children[i]); break;
			case Directive::UPLOAD_STORE:  applyUploadStore(children[i]); break;
			default: break;
		}
	}
	return _route;
}

void	RouteBuilder::applyAlias(const Directive* directive) {
	_route.setAlias(directive->getArgs()[0]);
}

void	RouteBuilder::applyIndex(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	if (!args.empty())
		_route.setIndex(args[0]);
}

void	RouteBuilder::applyAutoindex(const Directive* directive) {
	_route.setAutoindex(directive->getArgs()[0] == "on");
}

void	RouteBuilder::applyAllowMethods(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	for (std::size_t i = 0; i < args.size(); ++i) {
		_route.addAllowedMethod(args[i]);
	}
}

void	RouteBuilder::applyRedirect(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	Redirect	redirect;

	Converter::to(args[0], redirect.status, Converter::StatusCodeRange);
	redirect.url = args[1];
	_route.setRedirect(redirect);
}

void	RouteBuilder::applyCgiPass(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();
	_route.addCgi(args[0], args[1]);
}

void	RouteBuilder::applyUploadEnable(const Directive* directive) {
	_route.setUploadEnable(directive->getArgs()[0] == "on");
}

void	RouteBuilder::applyUploadStore(const Directive* directive) {
	_route.setUploadStore(directive->getArgs()[0]);
}
