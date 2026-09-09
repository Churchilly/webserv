#ifndef STATUS_HPP
# define STATUS_HPP

#include <string>
#include <map>

namespace HTTP
{
	namespace StatusCodes 
	{
		const int OK = 200;
		const int CREATED = 201;
		const int NO_CONTENT = 204;
	
		const int MOVED_PERMANENTLY = 301;
		const int FOUND = 302;
	
		const int BAD_REQUEST = 400;
		const int FORBIDDEN = 403;
		const int NOT_FOUND = 404;
		const int METHOD_NOT_ALLOWED = 405;
		const int REQUEST_TIMEOUT = 408;
		const int PAYLOAD_TOO_LARGE = 413;
		const int URI_TOO_LONG = 414;
		const int IM_A_TEAPOT = 418;
		const int HEADER_FIELDS_TOO_LARGE = 431;
	
		const int INTERNAL_ERROR = 500;
		const int NOT_IMPLEMENTED = 501;
		const int BAD_GATEWAY = 502;
		const int SERVICE_UNAVAILABLE = 503;
		const int GATEWAY_TIMEOUT = 504;
		const int HTTP_VERSION_NOT_SUPPORTED = 505;
	}
	class Status
	{
	private:
		static std::map<int, std::string>	_statuses;
		static void initStatuses();
	public:
		static std::string	getReason(int code);
	};

	class Exception : public std::exception
	{
	private:
		int			_code;
		std::string	_message;

		Exception();

	public:
		explicit Exception(int code)
			: _code(code), _message(Status::getReason(code)) {}

		~Exception() throw() {}

		int				getCode() const         { return _code; }
		const char*		what()    const throw() { return _message.c_str(); }
	};
}

#endif
