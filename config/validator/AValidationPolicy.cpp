#include "AValidationPolicy.hpp"

#include "algorithm"

AValidationPolicy::AValidationPolicy() {};

AValidationPolicy& 	AValidationPolicy::allowChild(const Directive::Type& type) {
	_allowed |= type;
	return *this;
}

AValidationPolicy& 	AValidationPolicy::requireChild(const Directive::Type& type) {
	_required |= type;
	return *this;
}

bool			AValidationPolicy::isAllowedChild(const Directive& directive) {
	return _allowed & directive.getType();
}

void	AValidationPolicy::validateRequiredChildren(const Directive& directive) {
	const std::vector<Directive*>	children = directive.getChildren();
	
	size_t	types = 0;
	for (std::vector<Directive*>::const_iterator it = children.begin();  it != children.end(); ++it) {
		types |= (*it)->getType();
	}

	if (_required != (types & _required)) {
		throw ValidationException("missing required child directive", directive.getLine());
	}
}

AValidationPolicy::~AValidationPolicy() {}