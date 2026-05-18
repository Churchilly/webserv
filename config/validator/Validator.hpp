#ifndef VALIDATOR_HPP
#define VALIDATOR_HPP

#include <map>
#include <string>
#include "../parser/Directive.hpp"
#include "AValidationPolicy.hpp"

class Validator
{
	private:
		const std::map<Directive::Type, AValidationPolicy*>	_registry;
		Directive*  _root;

		Validator(const Validator& ohter);
		Validator   &operator=(const Validator& ohter);

		static std::map<Directive::Type, AValidationPolicy*>	build_registry();
		
	private:
		Validator();
		Validator(Directive* _root);
		
		AValidationPolicy*	getPolicy(Directive *directive);

		void    validateDirective(Directive *directive);
		void    validate();

		class ValidatorException : public std::exception {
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
				ValidatorException(const std::string& msg, std::size_t line) : _msg (msg), _line(line), _formatted(format(msg, line)) {}
				virtual const char* what() const throw() { return _formatted.c_str(); }
				~ValidatorException() throw() {}
		};


		~Validator();
};

#endif