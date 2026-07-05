#ifndef DIRECTIVE_SCHEMA_HPP
# define DIRECTIVE_SCHEMA_HPP

# include <cstddef>
# include "Directive.hpp"

/* 	What is Schema?
	A schema is the blueprint or structure that defines how data is organized and stored in a database. 
	It outlines the tables, fields, relationships, views, indexes, and other elements within the database.
*/
struct DirectiveSchema
{
	Directive::Type		type;
	Directive::Kind		kind;
	std::size_t			max_args;
	std::size_t			min_args;
	std::size_t			allowed;
	std::size_t			required;
};

#endif
