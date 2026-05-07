#ifndef TOKENIZER_HPP
# define TOKENIZER_HPP

# include <istream>
# include <deque>
# include <string>
# include <sstream>
# include <cstddef>
# include "Token.hpp"

class Tokenizer
{
	private:		
		std::istream&      _in;
		std::deque<Token>  _buffer;
		std::size_t        _lineNum;

		static const std::string WHITESPACE;

		bool 	tokenize();
		void 	tokenizeLine(const std::string& line);

		bool 	isCommentStart(char c)	const;
		bool 	isSpecial(char c)		const;
		bool	isQuotedChar(char c)	const;
		bool	isUnquotedChar(char c)	const;
		bool	isWhitespace(char c)	const;

		std::size_t	skipWhitespace(const std::string& line, std::size_t i);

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

		bool empty() const;
		
		~Tokenizer();

		class TokenizerException : public std::exception {
            private:
                std::string _msg;
                std::size_t _line;
                std::string _formatted;

                std::string	format(const std::string& msg, std::size_t line) {
                    std::ostringstream os;
                    os << "line " << line << ": " << msg;
                    return os.str();
                }

            public:
                TokenizerException(const std::string& msg, std::size_t line)
                    : _msg(msg), _line(line), _formatted(format(msg, line)) {}

                virtual const char* what()    const throw() { return _formatted.c_str(); }
                std::size_t         getLine() const         { return _line; }
                virtual ~TokenizerException() throw() {}
        };
};

#endif
