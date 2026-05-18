#include "ValidationPolicy.hpp"

void	OnOffPolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.size() != 1)
		throw ValidationException("expects exactly one argument", directive->getLine());
	if (args[0] != "on" && args[0] != "off")
		throw ValidationException("expected 'on' or 'off'", directive->getLine());
}

void	DefaultPolicy::validateArgs(const Directive* directive) {
	if (!directive->hasValidArgCount())
		throw ValidationException("invalid argument count", directive->getLine());
}
