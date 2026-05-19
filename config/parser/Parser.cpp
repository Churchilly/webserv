#include "Parser.hpp"
#include "limits.h"
#include "../../utils/ScopeGuard/ScopeGuard.hpp"

Parser::Parser(std::istream& input) : _tokenizer(input), _registry(build_registry()) {}

std::map<std::string, Directive> Parser::build_registry() {
	
	std::map<std::string, Directive>	reg;

	reg["server"] = Directive(Directive::SERVER, 0, 0, 0, Directive::Block);
	reg["listen"] = Directive(Directive::LISTEN, 1, 1, 0, Directive::Simple);
	reg["route"] = Directive(Directive::ROUTE, 1, 1, 0, Directive::Block);
	reg["alias"] = Directive(Directive::ALIAS, 1, 1, 0, Directive::Simple);
	reg["index"] = Directive(Directive::INDEX, 0, ULLONG_MAX, 0, Directive::Simple);
	reg["autoindex"] = Directive(Directive::AUTOINDEX, 1, 1, 0, Directive::Simple);
	reg["allow_methods"] = Directive(Directive::ALLOW_METHODS, 0, ULLONG_MAX, 0, Directive::Simple);
	reg["client_max_body_size"] = Directive(Directive::CLIENT_MAX_BODY_SIZE, 1, 1, 0, Directive::Simple);
	reg["cgi_pass"] = Directive(Directive::CGI_PASS, 2, 2, 0, Directive::Simple);
	reg["status"] = Directive(Directive::STATUS, 2, ULLONG_MAX, 0, Directive::Simple);
	reg["error"] = Directive(Directive::ERROR_BLOCK, 0, 0, 0, Directive::Block);
	reg["redirect"] = Directive(Directive::REDIRECT, 2, 2, 0, Directive::Simple);
	reg["upload_enable"] = Directive(Directive::UPLOAD_ENABLE, 1, 1, 0, Directive::Simple);
	reg["upload_store"] = Directive(Directive::UPLOAD_STORE, 1, 1, 0, Directive::Simple);
	
	return reg;
}

Directive*	Parser::parse()  {
	return this->parseRootDirective();
}

Directive* Parser::createRootDirective() const {
    return new Directive(Directive::ROOT, 0, 0, 0, Directive::Root);
}

Directive*	Parser::createDirective(const Token& token) {
	if (token.getType() != Token::WORD) {
		throw ParserException("expected directive name, got " + Token::typeName(token.getType()), token.getLine());
	}

	std::map<std::string, Directive>::const_iterator it = _registry.find(token.getValue());
	if (it == _registry.end()) {
		throw ParserException("unknown directive: " + token.getValue(), token.getLine());
	}

	return new Directive(it->second, token.getLine());
}

Directive::Kind Parser::classify(const Token& token) {
	if (token.getType() != Token::WORD) {
		throw ParserException("expected directive name, got " + Token::typeName(token.getType()), token.getLine());
	}

	std::map<std::string, Directive>::const_iterator it = _registry.find(token.getValue());
	if (it == _registry.end()) {
		throw ParserException("unknown directive: " + token.getValue(), token.getLine());
	}

	return it->second.getKind();
}


void	Parser::parseArguments(Directive* directive, Token::Type delim) {
	while (!_tokenizer.empty() && !_tokenizer.peek().isDelimeter()) {
		directive->addArg(_tokenizer.next().getValue());
	}

	const Token &token = _tokenizer.next();
	if (token.getType() != delim) {
		throw ParserException(
			"'" + Directive::typeName(directive->getType()) +
			"' expected " + Token::typeName(delim) +
			" but got " + Token::typeName(token.getType()),
			token.getLine());
	}
}


Directive*	Parser::parseSimpleDirective() {
	const Token& token = _tokenizer.next();

	ScopeGuard<Directive*>	directive(createDirective(token));
	if (directive->getKind() != Directive::Simple) {
		throw ParserException("'" + token.getValue() + "' is not a simple directive", token.getLine());
	}
	parseArguments(directive.get(), Token::SEMICOLON);

	return directive.release();
}

Directive*	Parser::parseDirective() {
	return classify(_tokenizer.peek()) == Directive::Block ? parseBlockDirective() : parseSimpleDirective();
}

Directive*	Parser::parseBlockDirective() {
	const Token& command = _tokenizer.next();

	ScopeGuard<Directive*>	directive(createDirective(command));
	if (directive->getKind() != Directive::Block) {
		throw ParserException("'" + command.getValue() + "' is not a block directive", command.getLine());
	}

	parseArguments(directive.get(), Token::L_BRACE);
	while (!_tokenizer.empty() && !_tokenizer.peek().isDelimeter()) {
		ScopeGuard<Directive*>child(parseDirective());
		directive->addChild(child.get());
		child.release();
	}

	const Token& delim = _tokenizer.next();
	if (delim.getType() != Token::R_BRACE) {
		throw ParserException(
			"'" + Directive::typeName(directive->getType()) +
			"' expected " + Token::typeName(Token::R_BRACE) +
			" but got " + Token::typeName(delim.getType()),
			delim.getLine());
	}

	return directive.release();
}


/*	root             = block_direcive+ ;
	directive        = block_directive | simple_directive ;
	block_directive  = WORD[is_block] arg* "{" directive* "}" ;
	simple_directive = WORD[is_simple] arg+ ";" ;
	arg              = WORD | STRING ;							
*/
Directive*	Parser::parseRootDirective() {
	ScopeGuard<Directive*>	root(createRootDirective());

	while (!_tokenizer.empty()) {		
		ScopeGuard<Directive*> child(parseBlockDirective());
		root->addChild(child.get());
		child.release();
	}

	if (!root->hasChildren()) {
		throw ParserException("empty configuration file", _tokenizer.peek().getLine());
	}
	return root.release();
}

Parser::~Parser() {}
