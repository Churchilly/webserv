#ifndef CONVERTER_HPP
# define CONVERTER_HPP

# include <cstddef>
# include <string>
# include <sstream>

class Converter
{
	private:
		Converter();
		Converter(const Converter& other);
		Converter& operator=(const Converter& other);

	public:
		static bool intRange(long value);
		static bool bodySizeRange(std::size_t value);
		static bool ubyteRange(long value);
		static bool portRange(long value);
		static bool	StatusCodeRange(long value);
		static bool	isRedirectCode(long value);

		template <typename T, typename F>
		static bool	to(const std::string& str, T& out, F func) {
			std::stringstream ss(str);

			ss >> out;
			return  (!ss.fail() && ss.eof() && func(out));
		}

		static bool toInt(const std::string& str, int& out);
		static bool isAllNum(const std::string& str);
};

#endif
