#include "Response.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sstream>
#include <cerrno>

using HTTP::Response;
//private
Response::Response(const Response &other) : _request(other._request) {}
Response& Response::operator=(const Response &other) { (void)other; return *this; }

//helpers
std::string	Response::translateURI(const std::string& uri, const RouteConfig* route)
{
	if (route->getAlias().has())
	{
		std::string alias_path = route->getAlias().get();
		std::string route_path = route->getPath();
		std::string suffix = uri.substr(route_path.length());
		
		if (!alias_path.empty() && alias_path[alias_path.length() - 1] == '/' && !suffix.empty() && suffix[0] == '/')
			suffix = suffix.substr(1);
		else if (!alias_path.empty() && alias_path[alias_path.length() - 1] != '/' && (suffix.empty() || suffix[0] != '/'))
			alias_path += "/";
		return alias_path + suffix;
	}
	return std::string("./html") + uri;
}
std::string	Response::extractExtension(const std::string& path)
{
	std::size_t dot_pos = path.find_last_of('.');
	if (dot_pos == std::string::npos)
		return "";
	return path.substr(dot_pos);
}

void	Response::handleTrace(void)
{
	std::stringstream echo_header;

	echo_header << _request->getMethod() << " " 
	<< _request->getUri() 
	<< " " << _request->getVersion() << "\r\n";

	const std::vector< std::pair<std::string, std::string> >& req_headers = _request->getHeaders();
	for (size_t i = 0; i < req_headers.size(); ++i)
		echo_header << req_headers[i].first << ": " << req_headers[i].second << "\r\n";
	echo_header << "\r\n";

	std::string echoed_request_headers = echo_header.str();
	_status_code = HTTP::StatusCodes::OK; 
	_headers["Content-Type"] = "message/http";
	std::size_t total_content_length = echoed_request_headers.length();
	if (_request->isBodyOnDisk())
	{
		_file_fd = open(_request->getBodyFilePath().c_str(), O_RDONLY);
		if (_file_fd == -1)
		    throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
		struct ::stat	st;
		if (fstat(_file_fd, &st) == 0)
		{
		    total_content_length += st.st_size;
		    _file_size = st.st_size;
		}
	}
	else
	{
		total_content_length += _request->getBody().length();
		_body = echoed_request_headers + _request->getBody(); // Hepsini birleştir
	}

	std::stringstream ss_len;
	ss_len << total_content_length;
	_headers["Content-Length"] = ss_len.str();
	buildHeaders();
	if (_request->isBodyOnDisk())
		_response_buffer += echoed_request_headers;
	else
		_response_buffer += _body;
	_state = RESPONSE_READY;
	std::cout << "Ready to response." << std::endl;
}

void	Response::handleGet(const std::string& path, struct ::stat &file_stat)
{
	(void)path;
	(void)file_stat;
	//TODO
}
void	Response::handleDelete(const std::string& path)
{
	(void)path;
	//TODO
}

void	Response::handlePost(const std::string& path, const RouteConfig* route)
{
	(void)path;
	(void)route;
	//TODO
}

void	Response::serveAutoindex(const std::string& path, const std::string& uri)
{
	(void)path;
	(void)uri;
}


// addcgi

//public
Response::Response()
    : _request(NULL), _config(NULL), _status_code(200), _keep_alive(true),
      _state(RESPONSE_INIT), _file_fd(-1), _file_size(0), _bytes_sent(0)
{ _response_buffer.reserve(4096); }

Response::~Response()
{
    if (_file_fd != -1)
    {
        close(_file_fd);
        _file_fd = -1;
    }
}

void	Response::init(const Request *req, const ServerConfig *conf)
{
	_request = req;
	_config = conf;
	_state = RESPONSE_INIT; // also resets
	_status_code = 200;
	_keep_alive = true;
	_file_fd = -1;
	_file_size = 0;
	_bytes_sent = 0;
}

void	Response::clear()
{
	if (_file_fd != -1)
	{
		close(_file_fd);
		_file_fd = -1;
	}
	_request = NULL;
	_config = NULL;
	_headers.clear();
	_body.clear();
	_response_buffer.clear();
	_file_size = 0;
	_bytes_sent = 0;
	_state = RESPONSE_INIT;
}

void Response::determineKeepAlive()
{
	std::string conn_header = _request->getHeader("connection");

	if (!conn_header.empty())
	{
		if (conn_header.find("close") != std::string::npos || conn_header.find("Close") != std::string::npos)
			_keep_alive = false;
		else if (conn_header.find("keep-alive") != std::string::npos || conn_header.find("Keep-Alive") != std::string::npos)
			_keep_alive = true;
	}
	else
	{
		if (_request->getVersion() == "HTTP/1.0" || _request->getVersion() == "HTTP/0.9")
			_keep_alive = false;
		else
			_keep_alive = true;
	}
}

void Response::buildHeaders()
{
	std::stringstream ss;
	ss << "HTTP/1.1 " << _status_code << " " << HTTP::Status::getReason(_status_code) << "\r\n";
	ss << "Server: Webserv/1.0\r\n";
	ss << "Connection: " << (_keep_alive ? "keep-alive" : "close") << "\r\n";

	for (std::map<std::string, std::string>::const_iterator it = _headers.begin(); it != _headers.end(); ++it)
	{
		if (it->first == "Connection" || it->first == "connection")
			continue;
		ss << it->first << ": " << it->second << "\r\n";
	}
	ss << "\r\n";
	_response_buffer = ss.str();
}

void Response::process()
{
	if (_state != RESPONSE_INIT && _state != RESPONSE_STATIC_BUILDING)
		return;
    determineKeepAlive();
	if (_request->getMethod() == "TRACE") // just echo no need to checking
	{
		handleTrace();
		return;
	}
	std::cout << "my current method is: " <<_request->getMethod() << std::endl;
	const std::string &uri = _request->getPath();
	std::cout << "herebitch" << std::endl;
	const RouteConfig	*route = _config->matchRoute(uri);
	std::cout << "herebitch2" << std::endl;
	if (!route)
		throw HTTP::Exception(HTTP::StatusCodes::NOT_FOUND);
	if (!route->isMethodAllowed(_request->getMethod()))
		throw HTTP::Exception(HTTP::StatusCodes::METHOD_NOT_ALLOWED);
	std::cout << "herebitch3" << std::endl;
	if (route->getRedirect().has())
	{
		const Redirect &redir = route->getRedirect().get();
		_status_code = redir.status;
		_headers["Location"] = redir.url;
		_body.clear();
		buildHeaders();
		_state = RESPONSE_READY;
		return ;
	}
	std::cout << "herebitch" << std::endl;
	if (_request->getMethod() != "GET")
	{
		std::size_t payload_size;
		struct ::stat st;
		if (_request->isBodyOnDisk())
			payload_size = ::stat(_request->getBodyFilePath().c_str(), &st);
		else
			payload_size = _request->getBody().length();
		if (payload_size > _config->getClientMaxBodySize())
			throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);

	}
	
	std::string path = translateURI(uri, route);
	struct ::stat status;

	if (::stat(path.c_str(), &status) == -1)
		throw HTTP::Exception(HTTP::StatusCodes::NOT_FOUND);
	if (S_ISDIR(status.st_mode))
	{
		if (route->getIndex().has())
		{
			if (path[path.length() - 1] != '/')
				path += "/";
			path += route->getIndex().get();
			if (::stat(path.c_str(), &status) == -1)
				throw HTTP::Exception(HTTP::StatusCodes::NOT_FOUND);
			if (S_ISDIR(status.st_mode))
				throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);
		}
		else if (route->getAutoindex())
		{
			serveAutoindex(path, uri);
			return;
		}
		else throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);
	}
	if (access(path.c_str(), R_OK) != 0)
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);
	std::string extension = extractExtension(path);
	Optional<std::string> cgi = route->findCgi(extension);
	if (cgi.has())
	{
		std::cout << "here\n" << std::endl;
		// TODO::CGI
	}
	// if cgi options arent written just give the source code like nginx XD
	// no exception
	if (_request->getMethod() == "GET")
		handleGet(path, status);
	else if (_request->getMethod() == "POST")
		handlePost(path, route);
	else if (_request->getMethod() == "DELETE")
		handleDelete(path);

}

const std::string& Response::getNextChunk()
{
	if (!_response_buffer.empty())
		return _response_buffer;

    if (_file_fd != -1 && _state == RESPONSE_SENDING)
    {
		char read_buf[32768];
		ssize_t bytes_read = read(_file_fd, read_buf, sizeof(read_buf));
		if (bytes_read > 0)
			_response_buffer.assign(read_buf, bytes_read);
		else if (bytes_read == 0)
		{
			close(_file_fd);
			_file_fd = -1;
		}
		else if (bytes_read == -1 && errno != EINTR)
		{
			_keep_alive = false;
			close(_file_fd);
			_file_fd = -1;
		}
    }
    return _response_buffer;
}

void Response::updateBytesSent(std::size_t bytes)
{
	_bytes_sent += bytes;

	if (bytes >= _response_buffer.length())
		_response_buffer.clear();
	else
		_response_buffer.erase(0, bytes);

	if (_state == RESPONSE_READY)
		_state = RESPONSE_SENDING;

	if (_response_buffer.empty() && _file_fd == -1)
		_state = RESPONSE_DONE;
}

void Response::buildErrorResponse(int code)
{
    _status_code = code;
    
    if (_file_fd != -1)
    {
        close(_file_fd);
        _file_fd = -1;
    }
    _headers.clear();
    _response_buffer.clear();
    _body.clear();
    _file_size = 0;
    _bytes_sent = 0;
    if (code >= 400 && code != 404)
        _keep_alive = false;
    else
        determineKeepAlive();

    bool custom_page_loaded = false;

	if (_config)
	{
		const Optional<std::string> error_page_opt = _config->findErrorPage(code); // Config'e bu getter'ı eklemelisin
		if (error_page_opt.has())
		{
			std::string custom_page_path = error_page_opt.get();
			if (access(custom_page_path.c_str(), R_OK) == 0)
			{
				int fd = open(custom_page_path.c_str(), O_RDONLY);
				if (fd != -1)
				{
					char buf[8192];
					ssize_t bytes_read;
					while ((bytes_read = read(fd, buf, sizeof(buf))) > 0)
					    _body.append(buf, bytes_read);
					close(fd);
					_headers["Content-Type"] = "text/html";
					custom_page_loaded = true;
				}
			}
		}
	}

	if (!custom_page_loaded)
	{
		//default errpage like nginx
		std::stringstream ss;
		ss << HTTP::DefaultPages::HEADER
			<< code << HTTP::Status::getReason(code)
			<< HTTP::DefaultPages::MIDDLE_1
			<< code << HTTP::Status::getReason(code)
			<< HTTP::DefaultPages::MIDDLE_2;
		_body = ss.str();
		_headers["Content-Type"] = "text/html";
	}

    std::stringstream ss_len;
    ss_len << _body.length();
    _headers["Content-Length"] = ss_len.str();
    buildHeaders(); 

    _state = RESPONSE_READY;
}

bool Response::isReadyToSend() const
{
	return (_state == RESPONSE_READY || _state == RESPONSE_SENDING);
}

bool Response::isComplete() const { return (_state == RESPONSE_DONE); }

bool Response::shouldCloseConnection() const { return !_keep_alive; }