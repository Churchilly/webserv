#ifndef PARSER_HPP
#define PARSER_HPP


# include <istream>
# include "../lexer/Tokenizer.hpp"
# include "Directive.hpp"
# include "../directive/DirectiveRegistry.hpp"
# include "../../utils/Exception/BaseException.hpp"

class Parser
{
    private:
		Tokenizer			_tokenizer;
		DirectiveRegistry	_registry;

		const DirectiveSchema&	lookupSchema(const Token& token) const;

		Directive::Kind	classify(const Token& token);

        Directive*		parseBlockDirective();
		Directive*		parseSimpleDirective();
		Directive*		parseDirective();
		Directive*		parseRootDirective();

		void		parseArguments(const DirectiveSchema& schema, Directive* directive, Token::Type delim);

		Parser();
		Parser& operator=(const Parser& other);
		Parser(const Parser& other);

	public:
		Parser(std::istream& input);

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
