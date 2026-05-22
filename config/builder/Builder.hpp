#ifndef BUILDER_HPP
# define BUILDER_HPP

#include "../parser/Directive.hpp"
#include "../Config.hpp"
#include "../../utils/Exception/BaseException.hpp"

class Builder
{
	private:

		Builder(const Builder& other);
		const Builder& operator=(const Builder& other);

	public:
		Builder();
		Config	build(Directive *root);

		~Builder();

		class BuilderException : public BaseException {
			public:
				BuilderException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~BuilderException() throw() {}
		};
};

#endif
