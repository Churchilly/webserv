#include "Parser.hpp"
#include "../../utils/ScopeGuard/ScopeGuard.hpp"

Parser::Parser(std::istream& input) : _tokenizer(input), _registry() {}

Directive*	Parser::parse()  {
	return this->parseRootDirective();
}

const DirectiveSchema&	Parser::lookupSchema(const Token& token) const {
	if (token.getType() != Token::WORD) {
		throw ParserException("expected directive name, got " + Token::typeName(token.getType()), token.getLine());
	}

	const DirectiveSchema* schema = _registry.lookupByName(token.getValue());
	if (schema == NULL) {
		throw ParserException("unknown directive: " + token.getValue(), token.getLine());
	}
	return *schema;
}

Directive::Kind Parser::classify(const Token& token) {
	return lookupSchema(token).kind;
}

void	Parser::parseArguments(const DirectiveSchema& schema, Directive* directive, Token::Type delim) {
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

	if (!schema.allowsArgCount(directive->getArgs().size())) {
		throw ParserException(
			"'" + Directive::typeName(schema.type) + "' has invalid argument count",
			directive->getLine());
	}
}


Directive*	Parser::parseSimpleDirective() {
	const Token& token = _tokenizer.next();
	const DirectiveSchema& schema = lookupSchema(token);

	if (schema.kind != Directive::Simple) {
		throw ParserException("'" + token.getValue() + "' is not a simple directive", token.getLine());
	}

	ScopeGuard<Directive*>	directive(new Directive(schema.type, schema.kind, token.getLine()));
	parseArguments(schema, directive.get(), Token::SEMICOLON);

	return directive.release();
}

Directive*	Parser::parseDirective() {
	return classify(_tokenizer.peek()) == Directive::Block ? parseBlockDirective() : parseSimpleDirective();
}

Directive*	Parser::parseBlockDirective() {
	const Token& command = _tokenizer.next();
	const DirectiveSchema& schema = lookupSchema(command);

	if (schema.kind != Directive::Block) {
		throw ParserException("'" + command.getValue() + "' is not a block directive", command.getLine());
	}

	ScopeGuard<Directive*>	directive(new Directive(schema.type, schema.kind, command.getLine()));
	parseArguments(schema, directive.get(), Token::L_BRACE);

	std::size_t	seen = 0;
	while (!_tokenizer.empty() && !_tokenizer.peek().isDelimeter()) {
		ScopeGuard<Directive*>child(parseDirective());
		if (!schema.allowsChild(child->getType())) {
			throw ParserException("'" + Directive::typeName(child->getType()) + "' is not allowed inside '" + Directive::typeName(schema.type) + "'", child->getLine());
		}
		seen |= child->getType();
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

	if (!schema.hasRequiredChildren(seen)) {
		throw ParserException(
			"'" + Directive::typeName(schema.type) + "' is missing a required child directive",
			directive->getLine());
	}

	return directive.release();
}


/*	root      = directive+
	directive = WORD arg* ( ";" | "{" directive* "}" )
	arg       = WORD | STRING
*/
Directive*	Parser::parseRootDirective() {
	ScopeGuard<Directive*>	root(new Directive(Directive::ROOT, Directive::Root, 0));

	while (!_tokenizer.empty()) {
		ScopeGuard<Directive*> child(parseBlockDirective());
		if (child->getType() != Directive::SERVER) {
			throw ParserException("'" + Directive::typeName(child->getType()) + "' is not allowed at top level", child->getLine());
		}
		root->addChild(child.get());
		child.release();
	}

	if (!root->hasChildren()) {
		throw ParserException("empty configuration file", _tokenizer.peek().getLine());
	}

	return root.release();
}

Parser::~Parser() {}
