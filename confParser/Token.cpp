#include "Token.hpp"

Token::Token(const std::string& value, TokenType type) :	
	_value(value), 
	_type(type) {}

Token::Token(const Token& other) : 
	_value(other._value),
	_type(other._type) {}

Token& Token::operator=(const Token& other)
{
	if (this != &other)
	{
		_value  = other._value;
		_type   = other._type;
	}
	return *this;
}

Token::~Token() {}

const std::string& Token::getValue()  const { return _value; }
TokenType          Token::getType()   const { return _type; }
