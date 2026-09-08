#include <climits>
#include "DirectiveRegistry.hpp"

DirectiveRegistry::DirectiveRegistry() {

	_registry["server"] = makeSchema(Directive::SERVER, Directive::Block, 0, 0,
		Directive::LISTEN | Directive::ROUTE | Directive::ERROR_BLOCK | Directive::CLIENT_MAX_BODY_SIZE |
		Directive::SERVER_NAME,
		Directive::LISTEN);

	_registry["route"] = makeSchema(Directive::ROUTE, Directive::Block, 1, 1,
		Directive::ALIAS | Directive::INDEX | Directive::AUTOINDEX | Directive::ALLOW_METHODS |
		Directive::REDIRECT | Directive::CGI_PASS | Directive::UPLOAD_ENABLE | Directive::UPLOAD_STORE |
		Directive::CLIENT_MAX_BODY_SIZE);

	_registry["error"] = makeSchema(Directive::ERROR_BLOCK, Directive::Block, 0, 0,
		Directive::STATUS, Directive::STATUS);

	_registry["listen"]               = makeSchema(Directive::LISTEN, Directive::Simple, 1, 1);
	_registry["alias"]                = makeSchema(Directive::ALIAS, Directive::Simple, 1, 1);
	_registry["index"]                = makeSchema(Directive::INDEX, Directive::Simple, 1, 1);
	_registry["autoindex"]            = makeSchema(Directive::AUTOINDEX, Directive::Simple, 1, 1);
	_registry["allow_methods"]        = makeSchema(Directive::ALLOW_METHODS, Directive::Simple, 1, ULONG_MAX);
	_registry["client_max_body_size"] = makeSchema(Directive::CLIENT_MAX_BODY_SIZE, Directive::Simple, 1, 1);
	_registry["cgi_pass"]             = makeSchema(Directive::CGI_PASS, Directive::Simple, 2, 2);
	_registry["status"]               = makeSchema(Directive::STATUS, Directive::Simple, 2, ULONG_MAX);
	_registry["redirect"]             = makeSchema(Directive::REDIRECT, Directive::Simple, 2, 2);
	_registry["upload_enable"]        = makeSchema(Directive::UPLOAD_ENABLE, Directive::Simple, 1, 1);
	_registry["upload_store"]         = makeSchema(Directive::UPLOAD_STORE, Directive::Simple, 1, 1);
	_registry["server_name"]          = makeSchema(Directive::SERVER_NAME, Directive::Simple, 1, ULONG_MAX);
}

DirectiveSchema	DirectiveRegistry::makeSchema(Directive::Type type, Directive::Kind kind,
		std::size_t min_args, std::size_t max_args,
		std::size_t allowed, std::size_t required) {
	DirectiveSchema s;

	s.type = type;
	s.kind = kind;
	s.min_args = min_args;
	s.max_args = max_args;
	s.allowed = allowed;
	s.required = required;
	return s;
}

const DirectiveSchema*	DirectiveRegistry::lookupByName(const std::string& name) const {
	std::map<std::string, DirectiveSchema>::const_iterator it = _registry.find(name);
	if (it == _registry.end()) {
		return NULL;
	}
	return &it->second;
}

DirectiveRegistry::~DirectiveRegistry() {}
