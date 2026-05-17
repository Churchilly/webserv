#ifndef IValidationPolicy_HPP
# define IValidationPolicy_HPP

#include "../parser/Directive.hpp"
#include <vector>
#include <istream>
#include <sstream>

class AValidationPolicy
{
    private:
        std::size_t	_allowed;
        std::size_t	_required;

    public:
        AValidationPolicy();

		const AValidationPolicy&  operator=(const AValidationPolicy& other);
		AValidationPolicy(const AValidationPolicy& other);

        AValidationPolicy*	allowChild(const Directive::Type& type);
        AValidationPolicy*	requireChild(const Directive::Type& type);

        void			validateRequiredChildren(const Directive& directive);
		bool			isAllowedChild(const Directive& directive);

		virtual void	validateArgs(const Directive& directive) = 0;
        
		virtual ~AValidationPolicy();


		class ValidationException : public std::exception {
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
				ValidationException(const std::string& msg, std::size_t line) : _msg (msg), _line(line), _formatted(format(msg, line)) {}
				virtual const char* what() const throw() { return _formatted.c_str(); }
				~ValidationException() throw() {}
		};

};

#endif
