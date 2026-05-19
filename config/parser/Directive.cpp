#include "Directive.hpp"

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
	_args(other._args) {
		copyChildren(other.getChildren());
	}

Directive::Directive(const Directive &prototype, size_t line) :
	_type(prototype._type),
	_max_args(prototype._max_args),
	_min_args(prototype._min_args),
	_line(line),
	_kind(prototype._kind),
	_args(prototype._args)  {
		removeChildren();
		copyChildren(prototype.getChildren());
	}

Directive &Directive::operator=(const Directive &other) {
	if (this != &other) {
		this->_kind = other._kind;
		this->_min_args = other._min_args;
		this->_max_args = other._max_args;
		this->_type = other._type;
		this->_args = other._args;
		this->_line = other._line;
		removeChildren();
		copyChildren(other.getChildren());
	}
	return *this;
}

Directive::Type	Directive::getType()    const { return _type; }
Directive::Kind	Directive::getKind()    const { return _kind; }

std::string	Directive::typeName(Directive::Type type) {
	switch (type) {
		case ROOT:                 return "root";
		case SERVER:               return "server";
		case LISTEN:               return "listen";
		case ROUTE:                return "route";
		case ALIAS:                return "alias";
		case INDEX:                return "index";
		case AUTOINDEX:            return "autoindex";
		case ALLOW_METHODS:        return "allow_methods";
		case CLIENT_MAX_BODY_SIZE: return "client_max_body_size";
		case CGI_PASS:             return "cgi_pass";
		case ERROR_BLOCK:          return "error";
		case STATUS:               return "status";
		case REDIRECT:             return "redirect";
		case UPLOAD_ENABLE:        return "upload_enable";
		case UPLOAD_STORE:         return "upload_store";
		case UNKNOWN:              return "unknown";
	}
	return "unknown";
}

std::size_t		Directive::getMaxArgs() const { return _max_args; }
std::size_t		Directive::getMinArgs() const { return _min_args; }
std::size_t		Directive::getLine() const { return _line; }

const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }


void	Directive::addArg(const std::string& arg)	{ _args.push_back(arg); }
void	Directive::addChild(Directive* child)       { _children.push_back(child); }

bool	Directive::hasValidArgCount() const {return ( _args.size() <= _max_args && _args.size() >= _min_args);}
bool	Directive::hasChildren() const { return !_children.empty(); }

void	Directive::removeChildren() {
	std::vector<Directive*>::iterator it = _children.begin(), end = _children.end();
	
	for (; it != end; ++it) {
		delete *it;
	}
	_children.clear();
}

void	Directive::copyChildren(const std::vector<Directive*>& _other) {
	for (std::vector<Directive*>::const_iterator it = _other.begin(); it != _other.end(); ++it) {
		_children.push_back(new Directive(**it));
	}
}

Directive::~Directive() {
	removeChildren();
}