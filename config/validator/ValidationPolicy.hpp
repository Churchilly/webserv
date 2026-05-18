#ifndef VALIDATIONPOLICY_HPP
# define VALIDATIONPOLICY_HPP

# include "AValidationPolicy.hpp"

class OnOffPolicy   : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class DefaultPolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };

#endif
