#include "Token.hpp"

Token::Token(const std::string& value, TokenType type, std::size_t line, std::size_t column) :	
	_value(value), 
	_type(type),
	_line(line),
	_column(column) {}

Token::Token(const Token& other) : 
	_value(other._value),
	_type(other._type),
	_line(other._line), 
	_column(other._column) {}

Token& Token::operator=(const Token& other)
{
	if (this != &other)
	{
		_value  = other._value;
		_type   = other._type;
		_line   = other._line;
		_column = other._column;
	}
	return *this;
}

Token::~Token() {}

const std::string& Token::getValue()  const { return _value; }
TokenType          Token::getType()   const { return _type; }
std::size_t        Token::getLine()   const { return _line; }
std::size_t        Token::getColumn() const { return _column;}