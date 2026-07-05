#ifndef PARSER_HPP
#define PARSER_HPP


# include <istream>
# include <map>
# include "../lexer/Tokenizer.hpp"
# include "Directive.hpp"
# include "../../utils/Exception/BaseException.hpp"
# include "../directive/DirectiveRegistry.hpp"

class Parser
{
    private:
		Tokenizer			_tokenizer;
		const DirectiveRegistry&	_registry;
	
		Directive*	createDirective(const Token& token);
		Directive*	createRootDirective() const;

		Directive::Kind	classify(const Token& token);

        Directive*		parseBlockDirective();
		Directive*		parseSimpleDirective();
		Directive*		parseDirective();
		Directive*		parseRootDirective();

		void		parseArguments(Directive* directive, Token::Type delim);
		
		Parser();
		Parser& operator=(const Parser& other);
		Parser(const Parser& other);
    
	public:
		Parser(std::istream& input, DirectiveRegistry& registry);

		Directive*	parse();
        
		~Parser();

		class ParserException : public BaseException {
			public:
				ParserException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~ParserException() throw() {}
		};

};

#endif
