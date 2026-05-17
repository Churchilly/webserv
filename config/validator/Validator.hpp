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
        

        void    validate();

        ~Validator();
};

#endif