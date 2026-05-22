#ifndef VALIDATIONPOLICY_HPP
# define VALIDATIONPOLICY_HPP

# include "AValidationPolicy.hpp"

class OnOffPolicy   : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class DefaultPolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class StatusUrlPolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class AllowMethodsPolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class CgiPassPolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };
class BodySizePolicy : public AValidationPolicy { public: void	validateArgs(const Directive* directive); };


class ListenPolicy : public AValidationPolicy {
    public: void	validateArgs(const Directive* directive); 
    private: bool   isValidIPv4(const std::string& str);
};

#endif
