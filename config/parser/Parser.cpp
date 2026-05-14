#include "Parser.hpp"
#include "limits.h"

Parser::Parser(std::istream& input) : _tokenizer(input), _root(new Directive(Directive::ROOT, 0, 0, Directive::Simple)) {
	init_registry();
	_handler[Directive::Simple] = &Parser::parseSimpleDirective;
	_handler[Directive::Block] = &Parser::parseBlockDirective;
}

void Parser::init_registry() {
	_registry["server"] = Directive(Directive::SERVER, 0, 0, Directive::Block);
	_registry["listen"] = Directive(Directive::LISTEN, 1, 1, Directive::Simple);
	_registry["route"] = Directive(Directive::ROUTE, 1, 1, Directive::Block);
	_registry["alias"] = Directive(Directive::ALIAS, 1, 1, Directive::Simple);
	_registry["index"] = Directive(Directive::INDEX, 0, ULLONG_MAX, Directive::Simple);
	_registry["autoindex"] = Directive(Directive::AUTOINDEX, 1, 1, Directive::Simple);
	_registry["allow_methods"] = Directive(Directive::ALLOW_METHODS, 0, ULLONG_MAX, Directive::Simple);
	_registry["client_max_body_size"] = Directive(Directive::CLIENT_MAX_BODY_SIZE, 1, 1, Directive::Simple);
	_registry["cgi_pass"] = Directive(Directive::CGI_PASS, 2, 2, Directive::Simple);
	_registry["error_page"] = Directive(Directive::ERROR_BLOCK, 0, ULLONG_MAX, Directive::Block);
	_registry["error"] = Directive(Directive::ERROR_ENTRY, 2, 2, Directive::Simple);
	_registry["redirect"] = Directive(Directive::REDIRECT, 2, 2, Directive::Simple);
	_registry["upload_enable"] = Directive(Directive::UPLOAD_ENABLE, 1, 1, Directive::Simple);
	_registry["upload_store"] = Directive(Directive::UPLOAD_STORE, 1, 1, Directive::Simple);
}


Directive*	Parser::parse()  {
	this->parseDirective(_root); 
	return _root;
}

Directive*	Parser::createDirective(const std::string& name) {
	std::map<std::string, Directive>::const_iterator it = _registry.find(name);
	if (it == _registry.end()) {
		throw ParserException("unknown directive: " + name, _tokenizer.peek().getLine());
	}

	return new Directive(it->second);
}

void	Parser::parseArguments(Directive* directive, Token::Type delim) {
	
	while (!_tokenizer.empty() && !_tokenizer.peek().isDelimeter()) {
		directive->addArg(_tokenizer.next().getValue());
	}

	const Token &token = _tokenizer.next();
	if (token.getType() != delim) {
		throw ParserException("unexpected token: " + token.getValue(), token.getLine()); 
	}

	if (!directive->hasValidArgCount()) {
		throw ParserException("invalid args count: " + token.getValue(), token.getLine()); 
	}
}

void	Parser::parseDirective(Directive* parent) {
	Directive		*current = NULL;
	Directive::Type	type;

	while (!_tokenizer.empty()) {
		parent->addChild(
			current = createDirective(_tokenizer.next().getValue())
		);
		type = current->getType();
		(this->*_handler[type])(current);
	}
}

void	Parser::parseSimpleDirective(Directive* parent) {
	parseArguments(parent, Token::SEMICOLON);
}

void	Parser::parseBlockDirective(Directive* parent) {
	parseArguments(parent, Token::L_BRACE);
	
	if (_tokenizer.peek().getType() != Token::R_BRACE) {
		parseDirective(parent);
	}

	const Token &token = _tokenizer.next();
	if (token.getType() != Token::R_BRACE) {
		throw ParserException("unexpected token: " + token.getValue(), token.getLine()); 
	}
}

Parser::~Parser() { delete _root; }
