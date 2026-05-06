#ifndef TOKENIZER_HPP
# define TOKENIZER_HPP

# include <istream>
# include <deque>
# include <string>
# include <cstddef>
# include "Token.hpp"

class Tokenizer
{
	private:		
		std::istream&      _in;
		std::deque<Token>  _buffer;
		bool               _eof;

		static const std::string WHITESPACE;

		void 	tokenizeLine(const std::string& line);
		
		bool 	isCommentStart(char c)	const;
		bool 	isSpecial(char c)		const;
		bool	isQuotedChar(char c)	const;
		bool	isWhitespace(char c)	const;

		std::size_t	Tokenizer::skipWhitespace(const std::string& line, std::size_t i);

		typedef Token (Tokenizer::*LexHandler)(const std::string&, std::size_t&);

		Tokenizer::LexHandler getNextState(char c) const;

		Token lexWord(const std::string& line, std::size_t& i);
		Token lexQuotedWord(const std::string& line, std::size_t& i);
		Token lexUnquotedWord(const std::string& line, std::size_t& i);
		Token lexSpecial(const std::string& line, std::size_t& i);

		void  pushEOFToken();

		void  throwIfPendingError();

		Tokenizer(const Tokenizer&);
		Tokenizer& operator=(const Tokenizer&);

	public:
		Tokenizer(std::istream& in);

		const Token& peek();
		const Token& peek(std::size_t lookahead);

		Token next();

		bool empty();
		~Tokenizer();

		class TokenizerException : public std::exception {
            private:
                std::string _msg;
            public:
                TokenizerException(const std::string& m) : _msg(m) {}
                virtual const char* what() const throw() { return _msg.c_str(); }
                virtual ~TokenizerException() throw() {}
        };
};

#endif
