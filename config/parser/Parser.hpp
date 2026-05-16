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
		const std::map<std::string, Directive>	_registry;
	
		std::map<std::string, Directive>	build_registry();

		Directive*	createDirective(const Token& token);
		Directive*	createRootDirective() const;

		Directive::Kind	classify(const std::string& name);

        Directive*		parseBlockDirective();
		Directive*		parseSimpleDirective();
		Directive*		parseDirective();
		Directive*		parseRootDirective();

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
