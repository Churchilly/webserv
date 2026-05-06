#ifndef TOKEN_HPP
# define TOKEN_HPP

# include <string>
# include <cstddef>

enum TokenType
{
	WORD,       // server, 80, /api, localhost, ...
	L_BRACE,    // {
	R_BRACE,    // }
	SEMICOLON,  // ;
	EOF_TOKEN   // end of input
};

class Token
{
	private:
		std::string  _value;
		TokenType    _type;
		std::size_t  _line;
		std::size_t  _column;

	public:
		Token(const std::string& value, TokenType type, std::size_t line, std::size_t column);
		Token(const Token& other);
		Token& operator=(const Token& other);

		const std::string& getValue()  const;
		TokenType          getType()   const;
		std::size_t        getLine()   const;
		std::size_t        getColumn() const;

		~Token();
	};

#endif
