#include "Token.hpp"

Token::Token(const std::string& value, TokenType type, std::size_t line) :	
	_value(value), 
	_type(type),
	_line(line) {}

Token::Token(const Token& other) : 
	_value(other._value),
	_type(other._type) {}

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
Token::TokenType	Token::getType()   const { return _type; }
std::size_t			Token::getLine()   const { return _line; }
