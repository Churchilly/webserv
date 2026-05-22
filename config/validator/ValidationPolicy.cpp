#include "ValidationPolicy.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <set>
#include "../../utils/Converter/Converter.hpp"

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


bool	ListenPolicy::isValidIPv4(const std::string& str) {
	size_t count = 0;

	for  (size_t index = 0, dot = 0; index < str.size(); index = dot + 1) {
		dot	= str.find('.', index);
		const std::string& octet = str.substr(index, dot);
		
		int out;
		if (!Converter::isAllNum(octet) || !Converter::to<int>(octet, out, Converter::ubyteRange)) {
			return false;
		}
		count++;
	}
	return count == 4;
}

void	ListenPolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.size() != 1) {
		throw ValidationException("'listen' expects exactly one argument", directive->getLine());
	}

	const std::string& arg = args[0];
	if (arg.empty()) {
		throw ValidationException("'listen' argument cannot be empty", directive->getLine());
	}
	
	std::size_t delim = arg.find(':');
	if (delim == std::string::npos) {
		throw ValidationException("'listen' missing port", directive->getLine());
	}

	const	std::string &ip = arg.substr(0, delim);
	const	std::string &port = arg.substr(delim + 1);
	if (ip.empty() || port.empty()) {
			throw ValidationException("'listen' missing IP or port", directive->getLine());
	}

	long	portNum = 0;
	if (!Converter::isAllNum(port) || !Converter::to<long>(port, portNum, Converter::portRange)) {
		throw ValidationException("'listen' invalid port (expected 1-65535)", directive->getLine());
	}
	
	if (!isValidIPv4(ip)) {
		throw ValidationException("'listen' invalid IP address", directive->getLine());
	}
}

void	AllowMethodsPolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.empty()) {
		throw ValidationException("'allow_methods' expects at least one method", directive->getLine());
	}

	std::set<std::string> allowed;
	allowed.insert("GET");
	allowed.insert("POST");
	allowed.insert("DELETE");
	allowed.insert("TRACE");

	for (size_t index = 0; index < args.size(); ++index) {
		if (allowed.find(args[index]) == allowed.end()) {
			throw ValidationException("'allow_methods' expected GET, POST, DELETE or TRACE", directive->getLine());
		}
	}
}

void	CgiPassPolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.size() != 2) {
		throw ValidationException("'cgi_pass' expects extension and interpreter path", directive->getLine());
	}

	const std::string& ext = args[0];
	const std::string& interpreter = args[1];

	if (ext.empty() || ext[0] != '.' || ext.size() < 2) {
		throw ValidationException("'cgi_pass' extension must start with '.' (e.g. .php)", directive->getLine());
	}

	if (interpreter.empty()) {
		throw ValidationException("'cgi_pass' interpreter path cannot be empty", directive->getLine());
	}
}

void	StatusUrlPolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.size() < 2) {
		throw ValidationException("expects at least one status code and a URL", directive->getLine());
	}

	long code = 0;
	for (size_t index = 0; index < args.size() - 1; ++index) {
		if (!Converter::isAllNum(args[index]) || !Converter::to<long>(args[index], code, Converter::StatusCodeRange)) {
			throw ValidationException("expected valid status code (300-599)", directive->getLine());
		}
	}

	if (args[args.size() - 1].empty()) {
		throw ValidationException("target URL cannot be empty", directive->getLine());
	}
}

void	BodySizePolicy::validateArgs(const Directive* directive) {
	const std::vector<std::string>& args = directive->getArgs();

	if (args.size() != 1) {
		throw ValidationException("'client_max_body_size' expects exactly one argument", directive->getLine());
	}

	long	size = 0;
	if (!Converter::isAllNum(args[0]) || !Converter::to<long>(args[0], size, Converter::intRange)) {
		throw ValidationException("'client_max_body_size' expects a non-negative byte count", directive->getLine());
	}
}
