#include "Directive.hpp"

Directive::Directive() :
	_type(UNKNOWN),
	_max_args(0),
	_min_args(0),
	_is_block(false),
	_args(),
	_children() {}


Directive::Directive(Directive::Type type, std::size_t max_args, std::size_t min_args, bool is_block) :
	_type(type),
	_max_args(max_args),
	_min_args(min_args),
	_is_block(is_block),
	_args(),
	_children() {}

Directive::Type	Directive::getType() 	const { return _type; }
std::size_t		Directive::getMaxArgs() const { return _max_args; }
std::size_t		Directive::getMinArgs() const { return _min_args; }
const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }

bool	Directive::isBlock() const { return _is_block; }

void	Directive::addArg(const std::string& arg)    { _args.push_back(arg); }
void	Directive::addChild(Directive* child)       { _children.push_back(child); }

bool	Directive::isValidArgs() const {
	return _args.size() >= _min_args && _args.size() <= _max_args;
}

Directive::~Directive() {
	std::vector<Directive*>::iterator it = _children.begin(), end = _children.end();
	
	for (; it != end; ++it) {
		delete *it;
	}

}