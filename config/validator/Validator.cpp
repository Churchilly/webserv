#include "Validator.hpp"
#include "ValidationPolicy.hpp"
#include "ScopeGuard.hpp"

Validator::Validator() : _registry(build_registry()), _root(NULL) {}

Validator::Validator(Directive* root) : _registry(build_registry()), _root(root) {}

std::map<Directive::Type, AValidationPolicy*>	Validator::build_registry() {
	std::map<Directive::Type, AValidationPolicy*> r;

	r[Directive::ROOT] = (new RootPolicy())->requireChild(Directive::SERVER);

	r[Directive::SERVER] = (new ServerPolicy())
		->requireChild(Directive::LISTEN)
		->allowChild(Directive::ROUTE)
		->allowChild(Directive::ERROR_BLOCK)
		->allowChild(Directive::CLIENT_MAX_BODY_SIZE);

	r[Directive::ROUTE] = (new RoutePolicy())
		->allowChild(Directive::ALIAS)
		->allowChild(Directive::INDEX)
		->allowChild(Directive::AUTOINDEX)
		->allowChild(Directive::ALLOW_METHODS)
		->allowChild(Directive::REDIRECT)
		->allowChild(Directive::CGI_PASS)
		->allowChild(Directive::UPLOAD_ENABLE)
		->allowChild(Directive::UPLOAD_STORE);

	r[Directive::ERROR_BLOCK] = (new ErrorPolicy())->requireChild(Directive::STATUS);

	r[Directive::LISTEN]               = new ListenPolicy();
	r[Directive::ALIAS]                = new AliasPolicy();
	r[Directive::INDEX]                = new IndexPolicy();
	r[Directive::AUTOINDEX]            = new AutoindexPolicy();
	r[Directive::ALLOW_METHODS]        = new AllowMethodsPolicy();
	r[Directive::CLIENT_MAX_BODY_SIZE] = new ClientMaxBodySizePolicy();
	r[Directive::CGI_PASS]             = new CgiPassPolicy();
	r[Directive::STATUS]               = new StatusPolicy();
	r[Directive::REDIRECT]             = new RedirectPolicy();
	r[Directive::UPLOAD_ENABLE]        = new UploadEnablePolicy();
	r[Directive::UPLOAD_STORE]         = new UploadStorePolicy();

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
