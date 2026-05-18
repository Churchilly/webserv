#include "Validator.hpp"
#include "ValidationPolicy.hpp"
#include "ScopeGuard.hpp"

Validator::Validator() : _registry(build_registry()), _root(NULL) {}

Validator::Validator(Directive* root) : _registry(build_registry()), _root(root) {}

std::map<Directive::Type, AValidationPolicy*>	Validator::build_registry() {
	std::map<Directive::Type, AValidationPolicy*> r;

	r[Directive::ROOT] = (new DefaultPolicy())->requireChild(Directive::SERVER);

	r[Directive::SERVER] = (new DefaultPolicy())
		->requireChild(Directive::LISTEN)
		->allowChild(Directive::ROUTE)
		->allowChild(Directive::ERROR_BLOCK)
		->allowChild(Directive::CLIENT_MAX_BODY_SIZE);

	r[Directive::ROUTE] = (new DefaultPolicy())
		->allowChild(Directive::ALIAS)
		->allowChild(Directive::INDEX)
		->allowChild(Directive::AUTOINDEX)
		->allowChild(Directive::ALLOW_METHODS)
		->allowChild(Directive::REDIRECT)
		->allowChild(Directive::CGI_PASS)
		->allowChild(Directive::UPLOAD_ENABLE)
		->allowChild(Directive::UPLOAD_STORE);

	r[Directive::ERROR_BLOCK] = (new DefaultPolicy())->requireChild(Directive::STATUS);

	r[Directive::AUTOINDEX]            = new OnOffPolicy();
	r[Directive::UPLOAD_ENABLE]        = new OnOffPolicy();

	r[Directive::LISTEN]               = new DefaultPolicy();
	r[Directive::ALIAS]                = new DefaultPolicy();
	r[Directive::INDEX]                = new DefaultPolicy();
	r[Directive::ALLOW_METHODS]        = new DefaultPolicy();
	r[Directive::CLIENT_MAX_BODY_SIZE] = new DefaultPolicy();
	r[Directive::CGI_PASS]             = new DefaultPolicy();
	r[Directive::STATUS]               = new DefaultPolicy();
	r[Directive::REDIRECT]             = new DefaultPolicy();
	r[Directive::UPLOAD_STORE]         = new DefaultPolicy();

	return r;
}

AValidationPolicy*	Validator::getPolicy(Directive *directive) {
	std::map<Directive::Type, AValidationPolicy*>::const_iterator it = _registry.find(directive->getType());
	if (it == _registry.end()) {
		throw ValidatorException("unknown directive", directive->getLine());
	}

	return it->second;
}

void	Validator::validateDirective(Directive *directive) {	
	AValidationPolicy* policy = getPolicy(directive);
	policy->validateArgs(directive);
	policy->validateChildren(directive);

	const std::vector<Directive*>&	_children = directive->getChildren();
	size_t index = -1;
	while (++index < _children.size()) {
		validateDirective(_children[index]);
	}
}

void	Validator::validate() {
	validateDirective(_root);
}

Validator::~Validator() {
	for (std::map<Directive::Type, AValidationPolicy*>::const_iterator it = _registry.begin();
		 it != _registry.end(); ++it) {
		delete it->second;
	}
}
