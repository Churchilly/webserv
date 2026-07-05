#ifndef DIRECTIVE_SCHEMA_BUILDER_HPP
# define DIRECTIVE_SCHEMA_BUILDER_HPP

# include <cstddef>
# include <exception>
# include <string>
# include "Directive.hpp"
# include "DirectiveSchema.hpp"

class DirectiveSchemaBuilder
{
	private:
		DirectiveSchema	_schema;

	public:
		DirectiveSchemaBuilder();

		DirectiveSchemaBuilder&	type(Directive::Type type);
		DirectiveSchemaBuilder&	kind(Directive::Kind kind);
		DirectiveSchemaBuilder&	args(std::size_t min, std::size_t max);
		DirectiveSchemaBuilder&	allow(Directive::Type type);
		DirectiveSchemaBuilder&	require(Directive::Type type);

		DirectiveSchema	build() const;

		class IncompleteSchemaException : public std::exception {
			private:
				std::string	_msg;

			public:
				IncompleteSchemaException(const std::string& msg) : _msg(msg) {}
				virtual ~IncompleteSchemaException() throw() {}
				virtual const char*	what() const throw() { return _msg.c_str(); }
		};

		~DirectiveSchemaBuilder();
};

#endif
