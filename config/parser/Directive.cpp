#include "Directive.hpp"

namespace {
	void	deleteChildren(std::vector<Directive*>& children) {
		std::vector<Directive*>::iterator it = children.begin(), end = children.end();

		for (; it != end; ++it) {
			delete *it;
		}
		children.clear();
	}

	std::vector<Directive*>	copyChildren(const std::vector<Directive*>& children) {
		std::vector<Directive*> copy;
		std::vector<Directive*>::const_iterator it = children.begin(), end = children.end();

		try {
			for (; it != end; ++it) {
				copy.push_back(new Directive(**it));
			}
		} catch (...) {
			deleteChildren(copy);
			throw;
		}
		return copy;
	}
}

Directive::Directive() :
	_type(UNKNOWN),
	_max_args(0),
	_min_args(0),
	_line(0),
	_kind(Simple),
	_args(),
	_children() {}


Directive::Directive(Directive::Type type, std::size_t min_args, std::size_t max_args, std::size_t line, Directive::Kind kind) :
	_type(type),
	_max_args(max_args),
	_min_args(min_args),
	_line(line),
	_kind(kind),
	_args(),
	_children() {}

Directive::Directive(const Directive &other) :
	_type(other._type),
	_max_args(other._max_args),
	_min_args(other._min_args),
	_line(other._line),
	_kind(other._kind),
	_args(other._args),
	_children(copyChildren(other._children)) {}

Directive::Directive(const Directive &prototype, size_t line) :
	_type(prototype._type),
	_max_args(prototype._max_args),
	_min_args(prototype._min_args),
	_line(line),
	_kind(prototype._kind),
	_args(prototype._args),
	_children() {}

Directive &Directive::operator=(const Directive &other) {
	if (this != &other) {
		std::vector<Directive*> children = copyChildren(other._children);

		deleteChildren(this->_children);
		this->_kind = other._kind;
		this->_min_args = other._min_args;
		this->_max_args = other._max_args;
		this->_type = other._type;
		this->_line = other._line;
		this->_args = other._args;
		this->_children.swap(children);
	}
	return *this;
}

Directive::Type	Directive::getType()    const { return _type; }
Directive::Kind	Directive::getKind()    const { return _kind; }

std::size_t		Directive::getMaxArgs() const { return _max_args; }
std::size_t		Directive::getMinArgs() const { return _min_args; }
std::size_t		Directive::getLine() const { return _line; }

const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }


void	Directive::addArg(const std::string& arg)	{ _args.push_back(arg); }
void	Directive::addChild(Directive* child)       { _children.push_back(child); }

bool	Directive::hasValidArgCount() const {return ( _args.size() <= _max_args && _args.size() >= _min_args);}
bool	Directive::hasChildren() const { return !_children.empty(); }

Directive::~Directive() {
	deleteChildren(_children);
}
