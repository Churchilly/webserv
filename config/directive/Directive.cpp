#include "Directive.hpp"

Directive::Directive() : _name(), _line(0), _kind(Unknown), _args(), _children() {}

Directive::Directive(const std::string name, std::size_t line, Directive::Kind kind) : _name(name), _line(line), _kind(kind), _args(), _children() {}

Directive::Directive(const Directive& other) : _name(other._name), _line(other._line), _kind(other._kind), _args(other._args), _children() {
	copyChildren(other._children);
}

const std::string&	Directive::getName() const { return _name; }
Directive::Kind		Directive::getKind() const { return _kind; }
std::size_t			Directive::getLine() const { return _line; }

const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }

bool Directive::hasChildren() const { return !_children.empty(); } 

void	Directive::addArg(const std::string& arg) { _args.push_back(arg); }
void	Directive::addChild(Directive* child) { _children.push_back(child); }

void	Directive::removeChildren() {
	for (std::vector<Directive*>::const_iterator it = _children.begin(); it != _children.end(); ++it) {
		delete *it;
	}
	_children.clear();
}

void	Directive::copyChildren(const std::vector<Directive*>& children) {
	for (std::vector<Directive*>::const_iterator it = children.begin(); it != children.end(); ++it) {
		_children.push_back(new Directive(**it));
	}
}

Directive::~Directive() { removeChildren(); }

