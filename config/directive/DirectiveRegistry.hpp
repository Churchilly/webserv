#ifndef DIRECTIVE_REGISTRY_HPP
# define DIRECTIVE_REGISTRY_HPP

# include <map>
# include <string>
# include "../parser/Directive.hpp"
# include "DirectiveSchema.hpp"

/* https://www.d.umn.edu/~gshute/softeng/table-driven.html */
class DirectiveRegistry
{
	private:
		std::map<std::string, DirectiveSchema>	_registry;

		static DirectiveSchema	makeSchema(Directive::Type type, Directive::Kind kind,
			std::size_t min_args, std::size_t max_args,
			std::size_t allowed = 0, std::size_t required = 0);

		DirectiveRegistry(const DirectiveRegistry& other);
		DirectiveRegistry&	operator=(const DirectiveRegistry& other);
	public:
		DirectiveRegistry();

		const DirectiveSchema*	lookupByName(const std::string& name) const;

		~DirectiveRegistry();
};

#endif
