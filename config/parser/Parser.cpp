#include "Parser.hpp"
#include "limits.h"

Parser::Parser(std::istream& input) : _tokenizer(input), _root(new Directive(Directive::ROOT, 0, 0, false)) {}

void Parser::init_registry() {
	_registry["server"] = Directive(Directive::SERVER, 0, 0, true);
	_registry["listen"] = Directive(Directive::LISTEN, 1, 1, false);
	_registry["route"] = Directive(Directive::ROUTE, 1, 1, true);
	_registry["alias"] = Directive(Directive::ALIAS, 1, 1, false);
	_registry["index"] = Directive(Directive::INDEX, 0, ULLONG_MAX, false);
	_registry["autoindex"] = Directive(Directive::AUTOINDEX, 1, 1, false);
	_registry["allow_methods"] = Directive(Directive::ALLOW_METHODS, 0, ULLONG_MAX, false);
	_registry["client_max_body_size"] = Directive(Directive::CLIENT_MAX_BODY_SIZE, 1, 1, false);
	_registry["cgi_pass"] = Directive(Directive::CGI_PASS, 2, 2, false);
	_registry["error_page"] = Directive(Directive::ERROR_BLOCK, 0, ULLONG_MAX, true);
	_registry["error"] = Directive(Directive::ERROR_ENTRY, 2, 2, false);
	_registry["redirect"] = Directive(Directive::REDIRECT, 2, 2, false);
	_registry["upload_enable"] = Directive(Directive::UPLOAD_ENABLE, 1, 1, false);
	_registry["upload_store"] = Directive(Directive::UPLOAD_STORE, 1, 1, false);
}


Directive*	Parser::parse()  { return this->parseDirective(_root); }

Directive*	Parser::createDirective(const std::string& name) {
	std::map<std::string, Directive>::const_iterator it = _registry.find(name);
	if (it == _registry.end()) {
		throw ParserException("unknown directive: " + name, _tokenizer.peek().getLine());
	}

	return new Directive(it->second);
}

std::vector<std::string>	Parser::ParseArguments(Directive* directive) {
	return std::vector<std::string>();
}

Directive*	Parser::parseDirective(Directive* parent) {
	Directive*	directive = NULL;

	while (!_tokenizer.empty()) {
		const Token &command = _tokenizer.next();
		if (command.getType() == Token::EOF) {
			break;
		}

		directive = createDirective(command.getValue());
		ParseArguments(directive);
		if (directive->isBlock() && _tokenizer.next().getType() == Token::L_BRACE) {
			directive = parseDirective(directive);
		}
	}

	return directive;
}

Parser::~Parser() { delete _root; }
