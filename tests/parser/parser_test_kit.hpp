#ifndef PARSER_TEST_KIT_HPP
# define PARSER_TEST_KIT_HPP

# include "../../config/parser/Directive.hpp"
# include "../../config/parser/Parser.hpp"
# include <cstddef>
# include <iostream>
# include <sstream>
# include <string>
# include <vector>

class ExpectedNode
{
	private:
		Directive::Type				_type;
		std::vector<std::string>		_args;
		std::vector<ExpectedNode>	_children;

	public:
		ExpectedNode(Directive::Type type) : _type(type), _args(), _children() {}

		ExpectedNode&	arg(const std::string& value) {
			_args.push_back(value);
			return *this;
		}

		ExpectedNode&	child(const ExpectedNode& node) {
			_children.push_back(node);
			return *this;
		}

		Directive::Type					getType() const { return _type; }
		const std::vector<std::string>&	getArgs() const { return _args; }
		const std::vector<ExpectedNode>&	getChildren() const { return _children; }
};

inline ExpectedNode	expectedNode(Directive::Type type) { return ExpectedNode(type); }
inline ExpectedNode	root() { return expectedNode(Directive::ROOT); }
inline ExpectedNode	server() { return expectedNode(Directive::SERVER); }
inline ExpectedNode	listen() { return expectedNode(Directive::LISTEN); }
inline ExpectedNode	route() { return expectedNode(Directive::ROUTE); }
inline ExpectedNode	error() { return expectedNode(Directive::ERROR_BLOCK); }
inline ExpectedNode	status() { return expectedNode(Directive::STATUS); }
inline ExpectedNode	allowMethods() { return expectedNode(Directive::ALLOW_METHODS); }
inline ExpectedNode	indexDirective() { return expectedNode(Directive::INDEX); }
inline ExpectedNode	alias() { return expectedNode(Directive::ALIAS); }
inline ExpectedNode	autoindex() { return expectedNode(Directive::AUTOINDEX); }
inline ExpectedNode	clientMaxBodySize() { return expectedNode(Directive::CLIENT_MAX_BODY_SIZE); }
inline ExpectedNode	cgiPass() { return expectedNode(Directive::CGI_PASS); }
inline ExpectedNode	redirect() { return expectedNode(Directive::REDIRECT); }
inline ExpectedNode	uploadEnable() { return expectedNode(Directive::UPLOAD_ENABLE); }
inline ExpectedNode	uploadStore() { return expectedNode(Directive::UPLOAD_STORE); }

class ParserTestKit
{
	private:
		std::string		_source;
		Directive*		_root;

		ParserTestKit(const ParserTestKit&);
		ParserTestKit& operator=(const ParserTestKit&);

		static std::string	toString(std::size_t value) {
			std::string digits;

			if (value == 0)
				return "0";
			while (value != 0) {
				digits.insert(digits.begin(), static_cast<char>('0' + (value % 10)));
				value /= 10;
			}
			return digits;
		}

		bool	matchNode(const Directive* actual, const ExpectedNode& expected, const std::string& path) const {
			const std::vector<std::string>& expectedArgs = expected.getArgs();
			const std::vector<ExpectedNode>& expectedChildren = expected.getChildren();
			const std::vector<std::string>& actualArgs = actual->getArgs();
			const std::vector<Directive*>& actualChildren = actual->getChildren();

			if (actual->getType() != expected.getType()) {
				std::cerr << "    tree mismatch at " << path << ": directive type differs\n";
				return false;
			}
			if (actualArgs.size() != expectedArgs.size()) {
				std::cerr << "    tree mismatch at " << path << ": arg count differs\n";
				return false;
			}
			for (std::size_t i = 0; i < expectedArgs.size(); ++i) {
				if (actualArgs[i] != expectedArgs[i]) {
					std::cerr << "    tree mismatch at " << path << ": arg " << i << " differs\n";
					return false;
				}
			}
			if (actualChildren.size() != expectedChildren.size()) {
				std::cerr << "    tree mismatch at " << path << ": child count differs\n";
				return false;
			}
			for (std::size_t i = 0; i < expectedChildren.size(); ++i) {
				if (!matchNode(actualChildren[i], expectedChildren[i], path + "." + toString(i)))
					return false;
			}
			return true;
		}

	public:
		ParserTestKit() : _source(), _root(NULL) {}

		~ParserTestKit() { delete _root; }

		ParserTestKit&	source(const std::string& text) {
			_source = text;
			delete _root;
			_root = NULL;
			return *this;
		}

		ParserTestKit&	append(const std::string& text) {
			_source += text;
			delete _root;
			_root = NULL;
			return *this;
		}

		Directive*	parse() {
			std::istringstream input(_source);
			Parser parser(input);

			delete _root;
			_root = parser.parse();
			return _root;
		}

		bool	expectTree(const ExpectedNode& expected) {
			if (_root == NULL)
				parse();
			return matchNode(_root, expected, "root");
		}
};

#endif
