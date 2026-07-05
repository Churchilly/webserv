#ifndef TOKEN_HPP
# define TOKEN_HPP

# include <string>
# include <cstddef>


class Token
{
	public:
		enum Type { WORD, STRING, L_BRACE, R_BRACE, SEMICOLON, END };

	private:
		std::string 	_value;
		Type			_type;
		std::size_t		_line;

	public:
		Token(const std::string& value, Type type, std::size_t line);
		Token(const Token& other);
		Token& operator=(const Token& other);

		const std::string&	getValue()  const;
		Type				getType()   const;
		std::size_t			getLine()	const;

		bool				isDelimeter() const;

		static std::string	typeName(Type type);
		
		~Token();
};

#endif
