#ifndef TOKEN_HPP
# define TOKEN_HPP

# include <string>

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

	public:
		Token(const std::string& value, TokenType type);
		Token(const Token& other);
		Token& operator=(const Token& other);

		const std::string& getValue()  const;
		TokenType          getType()   const;

		~Token();
	};

#endif
