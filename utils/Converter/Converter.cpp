#include "Converter.hpp"

#include <climits>

bool	Converter::intRange(long value) { return value >= INT_MIN && value <= INT_MAX; }

bool	Converter::bodySizeRange(std::size_t value) { return value <= (std::size_t)INT_MAX; }

bool	Converter::ubyteRange(long value) { return value >= 0 && value <= 255; }

bool	Converter::portRange(long value) { return value >= 1 && value <= 65535; }

bool	Converter::StatusCodeRange(long value) { return value >= 300 && value <= 599; }

bool	Converter::isRedirectCode(long value) {
	return value == 301 || value == 302;
}

bool	Converter::isAllNum(const std::string& str)
{
	if (str.empty()) {
		return false;
	}

	for (std::size_t index = 0; index < str.size(); ++index) {
		if (str[index] > '9' || str[index] < '0') {
			return false;
		}
	}
    
	return true;
}
