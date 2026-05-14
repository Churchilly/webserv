#ifndef PARSER_HPP
#define PARSER_HPP


# include <istream>
# include <map>
# include "../lexer/Tokenizer.hpp"
# include "Directive.hpp"


class Parser
{
    private:
        Tokenizer	_tokenizer;
		Directive*	_root;
		std::map<std::string, Directive>	_registry;

		typedef void (Parser::*DirectiveHandler) (Directive* parent);

		DirectiveHandler _handler[2];

		void	init_registry();

		Directive* createDirective(const std::string& name);

        void		parseBlockDirective(Directive* parent);
		void		parseSimpleDirective(Directive* parent);
		void		parseDirective(Directive* parent);

		void		parseArguments(Directive* directive, Token::Type delim);
		
		Parser();
		Parser& operator=(const Parser& other);
		Parser(const Parser& other);
    
	public:
		Parser(std::istream& input);

		Directive*	parse();
        
		~Parser();

		class ParserException : public std::exception {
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
				ParserException(const std::string& msg, std::size_t line) : _msg (msg), _line(line), _formatted(format(msg, line)) {}
				virtual const char* what() const throw() { return _formatted.c_str(); }
				~ParserException() throw() {}
		};

};

#endif
