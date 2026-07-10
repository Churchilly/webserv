#ifndef DIRECTIVE_SCHEMA_HPP
# define DIRECTIVE_SCHEMA_HPP

# include <cstddef>
# include "../parser/Directive.hpp"

/* 	What is Schema?
	A schema is the blueprint or structure that defines how data is organized and stored in a database. 
	It outlines the tables, fields, relationships, views, indexes, and other elements within the database.
*/
struct DirectiveSchema
{
	Directive::Type		type;
	Directive::Kind		kind;
	std::size_t			min_args;
	std::size_t			max_args;
	std::size_t			allowed;
	std::size_t			required;

	bool	allowsArgCount(std::size_t n) const { return n >= min_args && n <= max_args; }
	bool	allowsChild(Directive::Type t) const { return (allowed & t) != 0; }
	bool	hasRequiredChildren(std::size_t seen) const { return (seen & required) == required; }
};

#endif
