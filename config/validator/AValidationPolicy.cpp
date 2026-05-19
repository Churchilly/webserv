#include "AValidationPolicy.hpp"

#include "algorithm"

AValidationPolicy::AValidationPolicy() : _allowed(0), _required(0) {};

AValidationPolicy::AValidationPolicy(const AValidationPolicy& other) : _allowed(other._allowed), _required(other._required) {};

const AValidationPolicy&  AValidationPolicy::operator=(const AValidationPolicy& other) {
	if (this != &other) {
		_allowed = other._allowed;
		_required = other._required;
	}
	return *this;
}

AValidationPolicy*	AValidationPolicy::allowChild(const Directive::Type& type) {
	_allowed |= type;
	return this;
}

AValidationPolicy*	AValidationPolicy::requireChild(const Directive::Type& type) {
	_required |= type;
	return allowChild(type);
}

bool	AValidationPolicy::isAllowedChild(Directive::Type type) {
	return (_allowed & type) != 0;
}

void	AValidationPolicy::validateChildren(const Directive* directive) {
	const std::vector<Directive*>&	children = directive->getChildren();

	size_t	types = 0;
	for (std::vector<Directive*>::const_iterator it = children.begin();  it != children.end(); ++it) {
		if (!isAllowedChild((*it)->getType())) {
			throw ValidationException(
				"'" + Directive::typeName((*it)->getType()) +
				"' is not allowed inside '" + Directive::typeName(directive->getType()) + "'",
				(*it)->getLine());
		}
		types |= (*it)->getType();
	}

	if (_required != (types & _required)) {
		throw ValidationException(
			"'" + Directive::typeName(directive->getType()) +
			"' is missing a required child directive",
			directive->getLine());
	}
}

AValidationPolicy::~AValidationPolicy() {}
