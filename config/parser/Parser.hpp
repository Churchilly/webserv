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

		void	init_registry();

		Directive*	parseServer(Directive* parent);
        Directive*	parseRoute(Directive* parent);
        Directive*	parseErrorBlock(Directive* parent);
		Directive*	parseDirective(Directive* parent);

		Parser();
		Parser& operator=(const Parser& other);
		Parser(const Parser& other);
    
	public:
		Parser(std::istream& input);

		Directive*	parse();
        
		~Parser();

};

#endif
