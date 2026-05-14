#include "Directive.hpp"

Directive::Directive() :
	_name(UNKNOWN),
	_max_args(0),
	_min_args(0),
	_type(Simple),
	_args(),
	_children() {}


Directive::Directive(Directive::Name name, std::size_t max_args, std::size_t min_args, Directive::Type type) :
	_name(name),
	_max_args(max_args),
	_min_args(min_args),
	_type(type),
	_args(),
	_children() {}

Directive::Directive(const Directive &other) :
	_name(other._name),
	_max_args(other._max_args),
	_min_args(other._min_args),
	_type(other._type),
	_args(other._args),
	_children(other._children) {}


Directive &Directive::operator=(const Directive &other) {
	if (this != &other) {
		this->_name = other._name;
		this->_min_args = other._min_args;
		this->_max_args = other._max_args;
		this->_type = other._type;
		this->_args = other._args;
		this->_children = other._children;
	}
}


Directive::Name	Directive::getName()    const { return _name; }
std::size_t		Directive::getMaxArgs() const { return _max_args; }
std::size_t		Directive::getMinArgs() const { return _min_args; }
Directive::Type	Directive::getType()    const { return _type; }

const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }

bool	Directive::isBlock() const { return _type == Block; }

void	Directive::addArg(const std::string& arg)	{ _args.push_back(arg); }
void	Directive::addChild(Directive* child)       { _children.push_back(child); }

bool	Directive::isValidArgs() const {
	return _args.size() >= _min_args && _args.size() <= _max_args;
}

bool	Directive::hasValidArgCount() const {return ( _args.size() <= _max_args && _args.size() >= _min_args);}

Directive::~Directive() {
	std::vector<Directive*>::iterator it = _children.begin(), end = _children.end();
	
	for (; it != end; ++it) {
		delete *it;
	}

}