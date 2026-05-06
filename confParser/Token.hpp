#ifndef TOKEN_HPP
# define TOKEN_HPP

# include <string>
# include <cstddef>


class Token
{
	public:
		enum TokenType { WORD, L_BRACE, R_BRACE, SEMICOLON, EOF_TOKEN };

	private:
		std::string 	_value;
		TokenType		_type;
		std::size_t		_line;

	public:
		Token(const std::string& value, TokenType type, std::size_t line);
		Token(const Token& other);
		Token& operator=(const Token& other);

		const std::string&	getValue()  const;
		TokenType			getType()   const;
		std::size_t			getLine()	const;

		~Token();
};

#endif
