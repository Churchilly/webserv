#include <climits>
#include "DirectiveRegistry.hpp"
#include "DirectiveSchemaBuilder.hpp"

DirectiveRegistry::DirectiveRegistry() {
	_registry["server"] = DirectiveSchemaBuilder().type(Directive::SERVER).kind(Directive::Block)
		.require(Directive::LISTEN).allow(Directive::ROUTE).allow(Directive::ERROR_BLOCK)
		.allow(Directive::CLIENT_MAX_BODY_SIZE)
		.build();

	_registry["route"] = DirectiveSchemaBuilder().type(Directive::ROUTE).kind(Directive::Block)
		.args(1, 1).allow(Directive::ALIAS).allow(Directive::INDEX).allow(Directive::AUTOINDEX).allow(Directive::ALLOW_METHODS)
		.allow(Directive::REDIRECT).allow(Directive::CGI_PASS).allow(Directive::UPLOAD_ENABLE).allow(Directive::UPLOAD_STORE)
		.build();

	_registry["error"] = DirectiveSchemaBuilder().type(Directive::ERROR_BLOCK).kind(Directive::Block)
		.require(Directive::STATUS)
		.build();

	_registry["listen"] = DirectiveSchemaBuilder().type(Directive::LISTEN).kind(Directive::Simple).args(1, 1)
		.build();

	_registry["alias"] = DirectiveSchemaBuilder().type(Directive::ALIAS).kind(Directive::Simple).args(1, 1)
		.build();

	_registry["index"] = DirectiveSchemaBuilder().type(Directive::INDEX).kind(Directive::Simple).args(0, ULLONG_MAX)
		.build();

	_registry["autoindex"] = DirectiveSchemaBuilder().type(Directive::AUTOINDEX).kind(Directive::Simple).args(1, 1)
		.build();

	_registry["allow_methods"] = DirectiveSchemaBuilder().type(Directive::ALLOW_METHODS).kind(Directive::Simple).args(0, ULLONG_MAX)
		.build();

	_registry["client_max_body_size"] = DirectiveSchemaBuilder().type(Directive::CLIENT_MAX_BODY_SIZE).kind(Directive::Simple).args(1, 1)
		.build();

	_registry["cgi_pass"] = DirectiveSchemaBuilder().type(Directive::CGI_PASS).kind(Directive::Simple).args(2, 2)
		.build();

	_registry["status"] = DirectiveSchemaBuilder().type(Directive::STATUS).kind(Directive::Simple).args(2, ULLONG_MAX)
		.build();

	_registry["redirect"] = DirectiveSchemaBuilder().type(Directive::REDIRECT).kind(Directive::Simple).args(2, 2)
		.build();

	_registry["upload_enable"] = DirectiveSchemaBuilder().type(Directive::UPLOAD_ENABLE).kind(Directive::Simple).args(1, 1)
		.build();

	_registry["upload_store"] = DirectiveSchemaBuilder().type(Directive::UPLOAD_STORE).kind(Directive::Simple).args(1, 1)
		.build();

    _registry["root"] = DirectiveSchemaBuilder().type(Directive::ROOT).kind(Directive::Simple)
		.build();
}

const DirectiveSchema*	DirectiveRegistry::lookupByName(const std::string& name) const {
	std::map<std::string, DirectiveSchema>::const_iterator it = _registry.find(name);
	if (it == _registry.end()) {
		return NULL;
	}
	return &it->second;
}

DirectiveRegistry::~DirectiveRegistry() {}
