#include "Parser.hpp"
#include "limits.h"

Parser::Parser(std::istream& input) : _tokenizer(input), _root(new Directive(Directive::Type::ROOT, 0, 0, false)) {}

void Parser::init_registry() {
	_registry["server"] = Directive(Directive::Type::SERVER, 0, 0, true);
	_registry["listen"] = Directive(Directive::Type::LISTEN, 1, 1, false);
	_registry["route"] = Directive(Directive::Type::ROUTE, 1, 1, true);
	_registry["alias"] = Directive(Directive::Type::ALIAS, 1, 1, false);
	_registry["index"] = Directive(Directive::Type::INDEX, 0, ULLONG_MAX, false);
	_registry["autoindex"] = Directive(Directive::Type::AUTOINDEX, 1, 1, false);
	_registry["allow_methods"] = Directive(Directive::Type::ALLOW_METHODS, 0, ULLONG_MAX, false);
	_registry["client_max_body_size"] = Directive(Directive::Type::CLIENT_MAX_BODY_SIZE, 1, 1, false);
	_registry["cgi_pass"] = Directive(Directive::Type::CGI_PASS, 2, 2, false);
	_registry["error_page"] = Directive(Directive::Type::ERROR_BLOCK, 0, ULLONG_MAX, true);
	_registry["error"] = Directive(Directive::Type::ERROR_ENTRY, 2, 2, false);
	_registry["redirect"] = Directive(Directive::Type::REDIRECT, 2, 2, false);
	_registry["upload_enable"] = Directive(Directive::Type::UPLOAD_ENABLE, 1, 1, false);
	_registry["upload_store"] = Directive(Directive::Type::UPLOAD_STORE, 1, 1, false);
}

Directive*	Parser::parse()  { return this->parseDirective(_root); }

Parser::~Parser() { delete _root; }

