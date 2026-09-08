#ifndef RESPONSE_HPP
# define RESPONSE_HPP

# include <map>
# include <ctime>
# include <sys/stat.h>
# include "Request.hpp"
# include "Status.hpp"
# include "ServerConfig.hpp"

namespace HTTP
{
	namespace DefaultPages
    {
        static const std::string HEADER = "<html>\r\n<head><title>";
        static const std::string MIDDLE_1 = "</title></head>\r\n<body>\r\n<center><h1>";
        static const std::string MIDDLE_2 = "</h1></center>\r\n<hr><center>webserv/1.0</center>\r\n</body>\r\n</html>\r\n";
    }
	class Response
	{
	private:
		enum ResponseState
		{
			RESPONSE_INIT,
			RESPONSE_STATIC_BUILDING,
			RESPONSE_CGI_WAITING,
			RESPONSE_CGI_BUILDING,
			RESPONSE_CGI_REAPING,
			RESPONSE_READY,
			RESPONSE_SENDING, // this is for big things
			RESPONSE_DONE
		};
		const Request						*_request;
		const ServerConfig					*_config;

		int									_status_code;
		bool								_keep_alive;
		ResponseState						_state;
		std::map<std::string, std::string>	_headers;
		std::string							_body;
		std::size_t							_body_sent;
	
		int									_file_fd; // if file_fd = -1 look _body for data if it have an fd look here for data to send
		std::size_t							_file_size;
		std::size_t							_bytes_sent;
		std::string							_response_buffer;

		std::string							_cgi_script_path;
		std::string							_cgi_interpreter;
		std::string							_path_info;
		pid_t								_cgi_pid;
		int									_cgi_stdin_fd;
		int									_cgi_stdout_fd;
		int									_cgi_body_fd;
		std::string							_cgi_body_buffer;
		std::size_t							_cgi_body_sent;
		std::string							_cgi_output_buffer;
		time_t								_cgi_last_activity;

		std::string							_session_id;
		int									_visit_count;


		void	determineKeepAlive();
		void	buildHeaders();
		Response(const Response &other);
		Response	&operator=(const Response &other);
		// process helpers
		std::string	translateURI(const std::string& uri, const RouteConfig* route);
		std::string	extractExtension(const std::string& path);
		void		handleTrace(void);
		void		handleGet(const std::string& path, struct ::stat &file_stat);
		void		handleDelete(const std::string& path);
		void		handlePost(const std::string& path, const RouteConfig* route);
		void		serveAutoindex(const std::string& path, const std::string& uri);
		void		handleCgi(const std::string& path, const std::string& interpreter);
		void		writeBodyTo(int fd);
		void		touchSession();
		// add cgi here dont need another class ithink

		char**	makeEnv();
		char**	makeArg();
		int		buildCgi();
		void	closeCgiBodyFd();
		void	touchCgiActivity();

	public:
		Response();
		~Response();
		// for performance i use init method instead of initing in constructor
		void		init(const Request *req, const ServerConfig *conf);
		void		clear();

		void		process();
		const		std::string& getNextChunk();
		void		updateBytesSent(std::size_t bytes);

		void		buildErrorResponse(int code);

		bool		isReadyToSend() const;
		bool		isComplete() const;
		bool		shouldCloseConnection() const;

		bool isCgiPending() const;
		bool isCgiReaping() const;
		int getCgiStdinFd() const;
		int getCgiStdoutFd() const;
		pid_t getCgiPid() const;
		void clearCgiStdinFd();
		void clearCgiStdoutFd();

		bool		writeCgiBody(int fd);
		bool		readCgiOutput(int fd);

		bool		finishCgi();
		bool		isCgiTimedOut(int timeout_seconds) const;
		void		abortCgi();
	};
}

#endif
