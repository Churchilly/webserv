#include "Token.hpp"

Token::Token(const std::string& value, Type type, std::size_t line) :	
	_value(value), 
	_type(type),
	_line(line) {}

Token::Token(const Token& other) : 
	_value(other._value),
	_type(other._type),
	_line(other._line) {}

Token& Token::operator=(const Token& other)
{
	if (this != &other)
	{
		_value  = other._value;
		_type   = other._type;
		_line   = other._line;
	}
	return *this;
}

Token::~Token() {}

const std::string&	Token::getValue()  const { return _value; }
Token::Type	Token::getType()   const { return _type; }
std::size_t			Token::getLine()   const { return _line; }

bool Token::isDelimeter() const {
	return (_type == Token::L_BRACE || _type == Token::R_BRACE || _type == Token::SEMICOLON);
}

std::string	Token::typeName(Token::Type type) {
	switch (type) {
		case WORD:      return "word";
		case STRING:    return "string";
		case L_BRACE:   return "'{'";
		case R_BRACE:   return "'}'";
		case SEMICOLON: return "';'";
		case END:       return "end of input";
	}
	return "unknown";
}
