#include "Converter.hpp"

#include <climits>

bool	Converter::intRange(long value) { return value >= INT_MIN && value <= INT_MAX; }

/*	The byte count is stored as a size_t, so it has to be range checked as one:
	handing it to a long predicate would convert it first, and every value past
	LONG_MAX would wrap into the accepted range. */
bool	Converter::bodySizeRange(std::size_t value) { return value <= (std::size_t)INT_MAX; }

bool	Converter::ubyteRange(long value) { return value >= 0 && value <= 255; }

bool	Converter::portRange(long value) { return value >= 1 && value <= 65535; }

bool	Converter::StatusCodeRange(long value) { return value >= 300 && value <= 599; }

// nginx accepts a redirect target for 301, 302, 303, 307 and 308
// (ngx_http_rewrite_module, 'return code URL'). We only allow the two codes
// HTTP::Status carries a reason phrase for; the rest would go out as
// "308 I'm a teapot", since getReason() falls back to 418 on a miss.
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
