#include "DirectiveSchemaBuilder.hpp"

DirectiveSchemaBuilder::DirectiveSchemaBuilder() : _schema() {}

DirectiveSchemaBuilder&	DirectiveSchemaBuilder::type(Directive::Type type) {
	 _schema.type = type; 
	 return *this; 
}

DirectiveSchemaBuilder&	DirectiveSchemaBuilder::kind(Directive::Kind kind) {
	_schema.kind = kind;
	return *this;
}

DirectiveSchemaBuilder&	DirectiveSchemaBuilder::args(std::size_t min, std::size_t max) { 
	_schema.min_args = min; 
	_schema.max_args = max; 
	return *this; 
}

DirectiveSchemaBuilder&	DirectiveSchemaBuilder::allow(Directive::Type type) {
	_schema.allowed |= type;
	return *this;
}

DirectiveSchemaBuilder&	DirectiveSchemaBuilder::require(Directive::Type type) {
	_schema.required |= type;
	return this->allow(type);
}

DirectiveSchema	DirectiveSchemaBuilder::build() const {
	if (_schema.type == Directive::UNKNOWN) {
		throw IncompleteSchemaException("DirectiveSchemaBuilder: type() must be set before build()");
	}

	if (_schema.kind == Directive::Unknown) {
		throw IncompleteSchemaException("DirectiveSchemaBuilder: kind() must be set before build()");
	}

	if (_schema.min_args > _schema.max_args) {
		throw IncompleteSchemaException("DirectiveSchemaBuilder: min_args cannot be greater than max_args");
	}

	return _schema;
}

DirectiveSchemaBuilder::~DirectiveSchemaBuilder() {}
