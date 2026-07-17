#include "Directive.hpp"

Directive::Directive()
	: _type(UNKNOWN), _kind(Unknown), _line(0),
	  _args(), _children() {}

Directive::Directive(Type type, Kind kind, std::size_t line)
	: _type(type), _kind(kind), _line(line),
	  _args(), _children() {}

Directive::Directive(const Directive& other)
	: _type(other._type), _kind(other._kind), _line(other._line),
	  _args(other._args), _children() {
	copyChildren(other._children);
}

Directive&	Directive::operator=(const Directive& other) {
	if (this != &other) {
		_type = other._type;
		_kind = other._kind;
		_line = other._line;
		_args = other._args;
		removeChildren();
		copyChildren(other._children);
	}
	return *this;
}

Directive::Type	Directive::getType() const { return _type; }
Directive::Kind	Directive::getKind() const { return _kind; }
std::size_t		Directive::getLine() const { return _line; }

const std::vector<std::string>&	Directive::getArgs() const { return _args; }
const std::vector<Directive*>&	Directive::getChildren() const { return _children; }

bool Directive::hasChildren() const { return !_children.empty(); }

void	Directive::addArg(const std::string& arg) { _args.push_back(arg); }
void	Directive::addChild(Directive* child) { _children.push_back(child); }

std::string	Directive::typeName(Type type) {
	switch (type) {
		case SERVER:				return "server";
		case LISTEN:				return "listen";
		case ROUTE:					return "route";
		case ALIAS:					return "alias";
		case INDEX:					return "index";
		case AUTOINDEX:				return "autoindex";
		case ALLOW_METHODS:			return "allow_methods";
		case CLIENT_MAX_BODY_SIZE:	return "client_max_body_size";
		case CGI_PASS:				return "cgi_pass";
		case ERROR_BLOCK:			return "error";
		case STATUS:				return "status";
		case REDIRECT:				return "redirect";
		case UPLOAD_ENABLE:			return "upload_enable";
		case UPLOAD_STORE:			return "upload_store";
		case SERVER_NAME:			return "server_name";
		case ROOT:					return "root";
		case UNKNOWN:				break;
	}
	return "unknown";
}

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
