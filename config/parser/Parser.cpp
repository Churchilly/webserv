#include "Parser.hpp"
#include "limits.h"
#include "../../utils/ScopeGuard/ScopeGuard.hpp"

Parser::Parser(std::istream& input, DirectiveRegistry& regisrty) : _tokenizer(input), _registry(regisrty) {}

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


/*	root      = directive+
	directive = WORD arg* ( ";" | "{" directive* "}" )
	arg       = WORD | STRING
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
