#ifndef DIRECTIVE_REGISTRY_HPP
# define DIRECTIVE_REGISTRY_HPP

# include <map>
# include <string>
# include "Directive.hpp"
# include "DirectiveSchema.hpp"

/* https://www.d.umn.edu/~gshute/softeng/table-driven.html */
class DirectiveRegistry
{
	private:
		std::map<std::string, DirectiveSchema>	_registry;

		DirectiveRegistry(const DirectiveRegistry& other);
		DirectiveRegistry&	operator=(const DirectiveRegistry& other);
	public:
		DirectiveRegistry();
		
		const DirectiveSchema*	lookupByName(const std::string& name) const;

		~DirectiveRegistry();
};

#endif
