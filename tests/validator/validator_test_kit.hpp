#ifndef VALIDATOR_TEST_KIT_HPP
# define VALIDATOR_TEST_KIT_HPP

# include "../../config/parser/Directive.hpp"
# include "../../config/parser/Parser.hpp"
# include "../../config/validator/Validator.hpp"
# include "../../config/validator/AValidationPolicy.hpp"
# include <cstddef>
# include <iostream>
# include <sstream>
# include <string>

class ValidatorTestKit
{
	private:
		std::string	_source;
		Directive*	_root;

		ValidatorTestKit(const ValidatorTestKit&);
		ValidatorTestKit& operator=(const ValidatorTestKit&);

		static bool	contains(const std::string& haystack, const std::string& needle) {
			return haystack.find(needle) != std::string::npos;
		}

	public:
		ValidatorTestKit() : _source(), _root(NULL) {}

		~ValidatorTestKit() { delete _root; }

		ValidatorTestKit&	source(const std::string& text) {
			_source = text;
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

		bool	expectValid() {
			try {
				if (_root == NULL)
					parse();
				Validator validator(_root);
				validator.validate();
			} catch (const AValidationPolicy::ValidationException& e) {
				std::cerr << "    expected valid config, got ValidationException: "
				          << e.what() << " (line " << e.line() << ")\n";
				return false;
			} catch (const std::exception& e) {
				std::cerr << "    expected valid config, got unexpected throw: " << e.what() << "\n";
				return false;
			}
			return true;
		}

		bool	expectInvalid() {
			try {
				if (_root == NULL)
					parse();
				Validator validator(_root);
				validator.validate();
			} catch (const AValidationPolicy::ValidationException&) {
				return true;
			} catch (const std::exception& e) {
				std::cerr << "    expected ValidationException, got: " << e.what() << "\n";
				return false;
			}
			std::cerr << "    expected ValidationException, but validation succeeded\n";
			return false;
		}

		bool	expectInvalidWith(const std::string& messageFragment) {
			try {
				if (_root == NULL)
					parse();
				Validator validator(_root);
				validator.validate();
			} catch (const AValidationPolicy::ValidationException& e) {
				if (contains(e.what(), messageFragment))
					return true;
				std::cerr << "    message mismatch: expected '" << messageFragment
				          << "' in '" << e.what() << "'\n";
				return false;
			} catch (const std::exception& e) {
				std::cerr << "    expected ValidationException, got: " << e.what() << "\n";
				return false;
			}
			std::cerr << "    expected ValidationException with '" << messageFragment
			          << "', but validation succeeded\n";
			return false;
		}

		bool	expectInvalidAtLine(std::size_t line) {
			try {
				if (_root == NULL)
					parse();
				Validator validator(_root);
				validator.validate();
			} catch (const AValidationPolicy::ValidationException& e) {
				if (e.line() == line)
					return true;
				std::cerr << "    line mismatch: expected " << line
				          << ", got " << e.line() << "\n";
				return false;
			} catch (const std::exception& e) {
				std::cerr << "    expected ValidationException, got: " << e.what() << "\n";
				return false;
			}
			std::cerr << "    expected ValidationException at line " << line
			          << ", but validation succeeded\n";
			return false;
		}
};

#endif
