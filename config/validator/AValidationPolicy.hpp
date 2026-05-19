#ifndef IValidationPolicy_HPP
# define IValidationPolicy_HPP

#include "../parser/Directive.hpp"
#include "../../utils/Exception/BaseException.hpp"
#include <vector>
#include <istream>
#include <sstream>

class AValidationPolicy
{
    private:
        std::size_t	_allowed;
        std::size_t	_required;

		bool			isAllowedChild(Directive::Type type);

    public:
        AValidationPolicy();

		const AValidationPolicy&  operator=(const AValidationPolicy& other);
		AValidationPolicy(const AValidationPolicy& other);

        AValidationPolicy*	allowChild(const Directive::Type& type);
        AValidationPolicy*	requireChild(const Directive::Type& type);

        void			validateChildren(const Directive* directive);
		virtual void	validateArgs(const Directive* directive) = 0;
        
		virtual ~AValidationPolicy();


		class ValidationException : public BaseException {
			public:
				ValidationException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~ValidationException() throw() {}
		};

};

#endif
