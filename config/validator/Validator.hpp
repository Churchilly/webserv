#ifndef VALIDATOR_HPP
#define VALIDATOR_HPP

#include <map>
#include <string>
#include "../parser/Directive.hpp"
#include "AValidationPolicy.hpp"
#include "../../utils/Exception/BaseException.hpp"

class Validator
{
	private:
		const std::map<Directive::Type, AValidationPolicy*>	_registry;
		Directive*  _root;

		Validator();
		Validator(const Validator& ohter);
		Validator   &operator=(const Validator& ohter);

		static std::map<Directive::Type, AValidationPolicy*>	build_registry();
		
	public:
		Validator(Directive* _root);
		
		AValidationPolicy*	getPolicy(Directive *directive);

		void    validateDirective(Directive *directive);
		void    validate();

		class ValidatorException : public BaseException {
			public:
				ValidatorException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~ValidatorException() throw() {}
		};


		~Validator();
};

#endif