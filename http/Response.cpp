#include "Logger.hpp"
#include "Response.hpp"
#include "Session.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sstream>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <vector>
#include <string.h>
#include <sys/wait.h>
#include <climits>
#include <cstdlib>
#include <csignal>

namespace
{
	/*	std::string::clear() keeps the capacity it grew to, and pooled clients are
		never destroyed, so without this a connection that once handled a large
		body would hold that memory for the lifetime of the worker. Swapping in a
		fresh string is the C++98 way to hand the pages back. Small buffers keep
		their capacity on purpose: re-allocating those every request would cost
		more than it saves. */
	const std::size_t	KEEP_CAPACITY_BYTES = 64 * 1024;

	void	releaseBuffer(std::string& buffer)
	{
		if (buffer.capacity() > KEEP_CAPACITY_BYTES)
			std::string().swap(buffer);
		else
			buffer.clear();
	}

	/*	Sized to the pipe buffer: a bigger read would only sit in our stack
		waiting for the child to drain the pipe. */
	const std::size_t	CGI_STREAM_CHUNK = 65536;

	/*	How much of _body is copied into the send buffer at a time. */
	const std::size_t	SEND_CHUNK = 65536;
}


using HTTP::Response;
//private
Response::Response(const Response &other) : _request(other._request) {}
Response& Response::operator=(const Response &other) { (void)other; return *this; }

//helpers
std::string	Response::translateURI(const std::string& uri, const RouteConfig* route)
{
	if (uri.find("..") != std::string::npos)
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);

	if (route->getAlias().has())
	{
		std::string alias_path = route->getAlias().get();
		std::string route_path = route->getPath();
		std::string suffix = (route_path.length() <= uri.length())
			? uri.substr(route_path.length()) : std::string();
		
		if (!alias_path.empty() && alias_path[alias_path.length() - 1] == '/' && !suffix.empty() && suffix[0] == '/')
			suffix = suffix.substr(1);
		else if (!alias_path.empty() && alias_path[alias_path.length() - 1] != '/' && !suffix.empty() && suffix[0] != '/')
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
	_body = echoed_request_headers;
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
		_body += _request->getBody();
	}

	std::stringstream ss_len;
	ss_len << total_content_length;
	_headers["Content-Length"] = ss_len.str();
	buildHeaders();
	_state = RESPONSE_READY;
}

namespace {
	// MIME for content type
	const char* mimeTypeFor(const std::string& extension)
	{
		if (extension == ".html" || extension == ".htm") return "text/html";
		if (extension == ".css") return "text/css";
		if (extension == ".js") return "application/javascript";
		if (extension == ".json") return "application/json";
		if (extension == ".txt") return "text/plain";
		if (extension == ".png") return "image/png";
		if (extension == ".jpg"|| extension == ".jpeg") return "image/jpeg";
		if (extension == ".gif") return "image/gif";
		if (extension == ".ico") return "image/x-icon";
		if (extension == ".pdf") return "application/pdf";
		else return "application/octet-stream"; // unknown
	}

	// script-like extensions that must never be served as plain source
	// when no cgi_pass claims them for this route
	bool isScriptExtension(const std::string& extension)
	{
		return extension == ".php" || extension == ".py" || extension == ".pl"
			|| extension == ".cgi" || extension == ".sh" || extension == ".rb"
			|| extension == ".asp" || extension == ".aspx" || extension == ".jsp";
	}

	/*	Blocking write to a regular file: absorbs a short write and reports a
		real failure instead of silently truncating. A zero return ends the loop
		too, so a stalled fd cannot spin here forever. */
	bool writeAll(int fd, const char *data, std::size_t size)
	{
		std::size_t written = 0;
		while (written < size)
		{
			ssize_t n = write(fd, data + written, size - written);
			if (n <= 0)
				return false;
			written += static_cast<std::size_t>(n);
		}
		return true;
	}
}

/*	Copies the request body into the upload destination. Both ends are regular
	files -- the spill file and the target -- so this stays a straight blocking
	copy; there is nothing useful for poll to report on a regular fd. What it
	must not do is discard the results: every write here used to go unchecked,
	so a full disk truncated the upload and the client still got 201 Created. */
void	Response::writeBodyTo(int fd)
{
	if (this->_request->isBodyOnDisk())
	{
		int src = open(this->_request->getBodyFilePath().c_str(), O_RDONLY);
		if (src == -1)
		{
			close(fd);
			throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
		}
		char buf[8192];
		ssize_t n;
		bool failed = false;
		while (!failed && (n = read(src, buf, sizeof(buf))) > 0)
			failed = !writeAll(fd, buf, static_cast<std::size_t>(n));
		if (n < 0)
			failed = true;
		close(src);
		if (failed)
		{
			close(fd);
			throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
		}
	}
	else
	{
		const std::string &body = this->_request->getBody();
		if (!writeAll(fd, body.data(), body.size()))
		{
			close(fd);
			throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
		}
	}
}

/*	_cgi_body_buffer doubles as the staging area for the streamed case: it holds
	one chunk of the spill file at a time, so it never exceeds CGI_STREAM_CHUNK.
	A body small enough to have stayed in memory has no file behind it and simply
	sits in the same buffer whole. Returns true once the child has the lot.

	Exactly one write per call: this used to loop until a write failed, so every
	write after the first was unpolled and the loop used the failure itself as
	its exit condition. Now it writes what the one EPOLLOUT it was handed says
	it may, and returns to the event loop. epoll is level-triggered here, so an
	unfinished body simply wakes us again. */
bool	Response::writeCgiBody(int fd)
{
	if (this->_cgi_body_sent >= this->_cgi_body_buffer.length())
	{
		if (this->_cgi_body_fd == -1)
			return true;

		char	chunk[CGI_STREAM_CHUNK];
		ssize_t	n = read(this->_cgi_body_fd, chunk, sizeof(chunk));
		if (n <= 0)
		{
			closeCgiBodyFd();
			return true;
		}
		this->_cgi_body_buffer.assign(chunk, static_cast<std::size_t>(n));
		this->_cgi_body_sent = 0;
	}

	ssize_t written = write(fd, this->_cgi_body_buffer.data() + this->_cgi_body_sent,
			this->_cgi_body_buffer.length() - this->_cgi_body_sent);
	/*	The pipe is full, or the child is gone. Either way we stop and wait
		for the next EPOLLOUT; a child that never drains is caught by the CGI
		timeout rather than by inspecting errno here. */
	if (written <= 0)
		return false;
	this->touchCgiActivity();
	this->_cgi_body_sent += static_cast<std::size_t>(written);

	/*	An in-memory body has no file behind it, so a buffer drained to the end
		is the whole body: say so now rather than burning another wakeup on it. */
	if (this->_cgi_body_sent >= this->_cgi_body_buffer.length()
		&& this->_cgi_body_fd == -1)
		return true;
	return false;
}

bool	Response::readCgiOutput(int fd)
{
	char buf[CGI_STREAM_CHUNK];
	ssize_t n = read(fd, buf, sizeof(buf));
	if (n > 0)
	{
		this->touchCgiActivity();
		this->_cgi_output_buffer.append(buf, n);
		return false;
	}
	if (n < 0)
		return false;
	return true;
}

void	Response::handleGet(const std::string& path, struct ::stat &file_stat)
{
	this->_file_fd = open(path.c_str(), O_RDONLY);
	if (this->_file_fd == -1)
		throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	this->_status_code = HTTP::StatusCodes::OK;
	this->_file_size = file_stat.st_size;

	std::stringstream ss_len;
	ss_len << this->_file_size;
	this->_headers["Content-Length"] = ss_len.str();
	this->_headers["Content-Type"] = mimeTypeFor(extractExtension(path));
	buildHeaders();

	this->_state = RESPONSE_READY;
}

void	Response::handleDelete(const std::string& path)
{
	if (unlink(path.c_str()) == -1)
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);

	this->_status_code = HTTP::StatusCodes::NO_CONTENT;
	this->_headers["Content-Length"] = "0";
	buildHeaders();

	this->_state = RESPONSE_READY;
}

void	Response::handlePost(const std::string& path, const RouteConfig* route)
{
	(void)path;
	if (!route->getUploadEnable() || !route->getUploadStore().has())
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);

	std::string uri = this->_request->getPath();
	std::size_t slash = uri.find_last_of('/');
	std::string filename = uri;
	if (slash != std::string::npos)
		filename = filename.substr(slash + 1);
	if (filename.empty())
		filename = "upload";

	std::string dest = route->getUploadStore().get();
	if (!dest.empty() && dest[dest.length() - 1] != '/')
		dest += "/";
	dest += filename;

	int fd = open(dest.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd == -1)
		throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	writeBodyTo(fd);
	close(fd);

	std::stringstream ss_len;
	this->_status_code = HTTP::StatusCodes::CREATED;
	this->_body = "Created: " + filename;
	this->_headers["Content-Type"] = "text/plain";
	ss_len << this->_body.length();
	this->_headers["Content-Length"] = ss_len.str();
	buildHeaders();
	this->_state = RESPONSE_READY;
}

void	Response::serveAutoindex(const std::string& path, const std::string& uri)
{
	DIR *dir = opendir(path.c_str());
	if (!dir)
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);

	std::stringstream html;
	html << "<html><head><title>Index of " << uri << "</title></head>" <<
		"<h1>Index of " << uri << "</h1>" <<
		"<ul>";

	struct dirent *entry = readdir(dir);
	std::string name;
	while (entry != NULL)
	{
		name = entry->d_name;
		html << "<li><a href=\"" << uri;
		if (!uri.empty() && uri[uri.length() - 1] != '/')
			html << "/";
		html << name << "\">" << name << "</a></li>";
		entry = readdir(dir);
	}
	html << "</ul></body></html>";
	closedir(dir);

	std::stringstream ss_len;
	this->_body = html.str();
	this->_status_code = HTTP::StatusCodes::OK;
	this->_headers["Content-Type"] = "text/html";
	ss_len << this->_body.length();
	this->_headers["Content-Length"] = ss_len.str();
	buildHeaders();
	this->_state = RESPONSE_READY;
}

// addcgi


//public
Response::Response()
    : _request(NULL), _config(NULL), _status_code(200), _keep_alive(true),
      _state(RESPONSE_INIT), _body_sent(0), _file_fd(-1), _file_size(0), _bytes_sent(0),
      _cgi_pid(-1), _cgi_stdin_fd(-1), _cgi_stdout_fd(-1), _cgi_body_fd(-1), _cgi_body_sent(0),
      _cgi_last_activity(0), _visit_count(0)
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
	_state = RESPONSE_INIT;
	_status_code = 200;
	_keep_alive = true;
	_file_fd = -1;
	_file_size = 0;
	_bytes_sent = 0;
	releaseBuffer(_body);
	_body_sent = 0;
	this->_cgi_pid = -1;
	this->_cgi_stdin_fd = -1;
	this->_cgi_stdout_fd = -1;
	this->_cgi_body_sent = 0;
	this->_cgi_body_fd = -1;
	releaseBuffer(this->_cgi_output_buffer);
	releaseBuffer(this->_cgi_body_buffer);
	this->_cgi_last_activity = 0;
	this->_session_id.clear();
	this->_visit_count = 0;
	this->_path_info.clear();
}

void	Response::clear()
{
	closeCgiBodyFd();
	/*	Last line of defence. A connection torn down mid-CGI must not leave the
		child behind: this object goes straight back into the client pool, so
		nobody would ever wait on that pid again. */
	if (_cgi_pid != -1)
	{
		kill(_cgi_pid, SIGKILL);
		waitpid(_cgi_pid, NULL, 0);
		_cgi_pid = -1;
	}
	if (_file_fd != -1)
	{
		close(_file_fd);
		_file_fd = -1;
	}
	if (_cgi_stdin_fd != -1)
	{
		close(_cgi_stdin_fd);
		_cgi_stdin_fd = -1;
	}
	if (_cgi_stdout_fd != -1)
	{
		close(_cgi_stdout_fd);
		_cgi_stdout_fd = -1;
	}
	_request = NULL;
	_config = NULL;
	_headers.clear();
	releaseBuffer(_body);
	releaseBuffer(_response_buffer);
	_file_size = 0;
	_bytes_sent = 0;
	_body_sent = 0;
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

void Response::touchSession()
{
	std::string session_id = _request->getCookie("session_id");
	if (session_id.empty())
	{
		session_id = Session::createId();
		this->_headers["Set-Cookie"] = "session_id=" + session_id;
	}
	this->_session_id = session_id;
	this->_visit_count = Session::touch(session_id);
	std::stringstream ss_visit;
	ss_visit << this->_visit_count;
	this->_headers["X-Visit-Count"] = ss_visit.str();
}

void	Response::handleCgi(const std::string& path, const std::string& interpreter)
{
	this->_cgi_interpreter = interpreter;

	char abs_path[PATH_MAX];
	if (realpath(path.c_str(), abs_path) != NULL)
		this->_cgi_script_path = abs_path;
	else
		this->_cgi_script_path = path;

	/*	Hold the spill file open and feed it to the child a chunk at a time.
		Reading it back into memory here undid the whole point of spilling: with
		several large uploads in flight a worker carried every one of them in its
		heap at once, on top of the copy already on disk. */
	if (this->_request->isBodyOnDisk())
	{
		this->_cgi_body_fd = open(this->_request->getBodyFilePath().c_str(), O_RDONLY);
		if (this->_cgi_body_fd == -1)
			Logger::warn("DIAG500 cgi-open-body errno=" + std::string(std::strerror(errno))), throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	}
	else
		this->_cgi_body_buffer = this->_request->getBody();

	this->buildCgi();
	this->_state = RESPONSE_CGI_WAITING;
}

void Response::process()
{
	if (_state != RESPONSE_INIT && _state != RESPONSE_STATIC_BUILDING)
		return;
    determineKeepAlive();

	if (_request->getMethod() == "TRACE")
	{
		handleTrace();
		return;
	}
	const std::string &uri = _request->getPath();
	const RouteConfig	*route = _config->matchRoute(uri);
	if (!route)
		throw HTTP::Exception(HTTP::StatusCodes::NOT_FOUND);
	if (!route->isMethodAllowed(_request->getMethod()))
	{
		throw HTTP::Exception(HTTP::StatusCodes::METHOD_NOT_ALLOWED);
	}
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
	if (_request->getMethod() != "GET")
	{
		/*	The parser already enforced this cap while reading; this is the
			backstop for a body that reached us another way. */
		std::size_t payload_size = 0;
		struct ::stat st;
		if (_request->isBodyOnDisk())
		{
			if (::stat(_request->getBodyFilePath().c_str(), &st) == 0)
				payload_size = static_cast<std::size_t>(st.st_size);
		}
		else
			payload_size = _request->getBody().length();
		if (payload_size > _config->resolveMaxBodySize(route))
			throw HTTP::Exception(HTTP::StatusCodes::PAYLOAD_TOO_LARGE);

	}
	
	std::string cgi_uri = uri;
	std::string path = translateURI(cgi_uri, route);
	std::string extension = extractExtension(path);
	Optional<std::string> cgi = route->findCgi(extension);

	if (!cgi.has())
	{
		std::size_t pos = 0;
		while ((pos = uri.find('/', pos + 1)) != std::string::npos)
		{
			std::string candidate_uri = uri.substr(0, pos);
			std::string candidate_path = translateURI(candidate_uri, route);
			std::string candidate_ext = extractExtension(candidate_path);
			Optional<std::string> candidate_cgi = route->findCgi(candidate_ext);
			if (candidate_cgi.has())
			{
				cgi_uri = candidate_uri;
				path = candidate_path;
				extension = candidate_ext;
				cgi = candidate_cgi;
				this->_path_info = uri.substr(pos);
				break;
			}
		}
	}

	/*	A script addressed directly has no trailing segments, so RFC 3875 would
		leave PATH_INFO empty. cgi_tester refuses to run without it ("PATH_INFO
		not found") and checks it against the request path, so hand it that.
		The path-info form above keeps the RFC meaning: only the extra segments. */
	if (cgi.has() && this->_path_info.empty())
		this->_path_info = uri;
	// when method is POST code shouldnt throw 404 bcs of non existing files
	// l8r
	if (this->_request->getMethod() == "POST" && !cgi.has())
	{
		touchSession();
		handlePost(path, route);
		return ;
	}

	/*	A matched cgi_pass owns the request: the interpreter is what runs, so the
		script file itself need not exist. nginx hands a mapped extension to its
		backend the same way. The static resolution below is only for requests
		that no handler claimed. */
	if (cgi.has())
	{
		touchSession();
		handleCgi(path, cgi.get());
		return ;
	}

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

	touchSession();

	// if cgi options arent written just give the source code like nginx XD
	// no exception -- except for script-like extensions, which must never
	// leak their source when no cgi_pass claims them
	if (isScriptExtension(extension))
		throw HTTP::Exception(HTTP::StatusCodes::FORBIDDEN);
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

	/*	The body is handed out a slice at a time instead of being concatenated
		onto the header buffer. Appending it cost a full copy of the body, and
		then updateBytesSent() erase()d from the front of that copy on every
		send -- quadratic in the size of the body. A 100 MB CGI response now
		exists once, in _body, and is read out of it in place. */
	if (_body_sent < _body.length())
	{
		std::size_t remaining = _body.length() - _body_sent;
		std::size_t chunk = (remaining < SEND_CHUNK) ? remaining : SEND_CHUNK;
		_response_buffer.assign(_body, _body_sent, chunk);
		_body_sent += chunk;
		return _response_buffer;
	}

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
			_state = RESPONSE_DONE;
		}
		else if (bytes_read == -1)
		{
			_keep_alive = false;
			close(_file_fd);
			_file_fd = -1;
			_state = RESPONSE_DONE;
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

	if (_response_buffer.empty() && _file_fd == -1 && _body_sent >= _body.length())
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
    releaseBuffer(_response_buffer);
    releaseBuffer(_body);
    _file_size = 0;
    _bytes_sent = 0;
    _body_sent = 0;
    if (code >= 400 && code != 404)
        _keep_alive = false;
    else
        determineKeepAlive();

    bool custom_page_loaded = false;

	if (_config)
	{
		const Optional<std::string> error_page_opt = _config->findErrorPage(code);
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

void	Response::closeCgiBodyFd()
{
	if (this->_cgi_body_fd != -1)
	{
		close(this->_cgi_body_fd);
		this->_cgi_body_fd = -1;
	}
}

/*	Every byte that moves in either direction pushes the CGI deadline out. */
void	Response::touchCgiActivity()
{
	this->_cgi_last_activity = time(NULL);
}

bool Response::isCgiReaping() const { return (this->_state == RESPONSE_CGI_REAPING); }

bool Response::isCgiPending() const {
	return (this->_state == RESPONSE_CGI_WAITING || this->_state == RESPONSE_CGI_BUILDING);
}

pid_t Response::getCgiPid() const { return this->_cgi_pid; }

int Response::getCgiStdinFd() const { return this->_cgi_stdin_fd; }

int Response::getCgiStdoutFd() const { return this->_cgi_stdout_fd; }

void Response::clearCgiStdinFd() { this->_cgi_stdin_fd = -1; }

void Response::clearCgiStdoutFd() { this->_cgi_stdout_fd = -1; }

namespace {
	void pushKeyValue(std::vector<char *>& vec, const std::string& key, const std::string& val)
	{
		std::stringstream ss;
		ss << key << "=" << val;
		vec.push_back(strdup(ss.str().c_str()));
	}

	// we might use this in other funcitons also. handleTrace f.e.
	std::size_t getBodyLength(const HTTP::Request* req)
	{
		if (req->isBodyOnDisk())
		{
				struct ::stat st;
				::stat(req->getBodyFilePath().c_str(), &st);
				return st.st_size;
		}
		return req->getBody().length();
	}

	std::string headerNameForEnv(const std::string& name)
	{
		std::string new_name;

		new_name = name;
		for (std::size_t i = 0; i < name.length(); i++)
		{
			if (new_name[i] == '-')
				new_name[i] = '_';
			else
				new_name[i] = std::toupper(static_cast<unsigned char>(new_name[i]));
		}
		return "HTTP_" + new_name;
	}
}

char**	Response::makeEnv() {
	std::vector<char*> env_list;
	const Request *req = this->_request;

	std::stringstream body_len_ss;
	body_len_ss << getBodyLength(req);

	pushKeyValue(env_list, "CONTENT_LENGTH", body_len_ss.str());
	pushKeyValue(env_list, "REQUEST_METHOD", req->getMethod());
	pushKeyValue(env_list, "QUERY_STRING", req->getQuery());
	pushKeyValue(env_list, "CONTENT_TYPE", req->getHeader("content-type"));
	std::string script_name = req->getPath();
	if (!this->_path_info.empty() && this->_path_info.length() < script_name.length())
		script_name = script_name.substr(0, script_name.length() - this->_path_info.length());
	pushKeyValue(env_list, "SCRIPT_NAME", script_name);
	pushKeyValue(env_list, "SCRIPT_FILENAME", this->_cgi_script_path);
	pushKeyValue(env_list, "PATH_INFO", this->_path_info);
	pushKeyValue(env_list, "REQUEST_URI", req->getUri());
	pushKeyValue(env_list, "SERVER_PROTOCOL", req->getVersion());
	pushKeyValue(env_list, "GATEWAY_INTERFACE", "CGI/1.1");
	pushKeyValue(env_list, "REDIRECT_STATUS", "200");

	std::stringstream visit_count_ss;
	visit_count_ss << this->_visit_count;
	pushKeyValue(env_list, "VISIT_COUNT", visit_count_ss.str());

	const std::vector<Listen>& listens = this->_config->getListens();
	if (!listens.empty())
	{
		pushKeyValue(env_list, "SERVER_NAME", listens[0].ipv4);
		std::stringstream port_ss;
		port_ss << listens[0].port;
		pushKeyValue(env_list, "SERVER_PORT", port_ss.str());
	}

	const std::vector< std::pair<std::string, std::string> >& req_headers = req->getHeaders();
	for (size_t i = 0; i < req_headers.size(); ++i)
		pushKeyValue(env_list, headerNameForEnv(req_headers[i].first), req_headers[i].second);

	env_list.push_back(NULL);

	char **envp = new char *[env_list.size()];
	for (std::size_t i = 0; i < env_list.size(); ++i)
		envp[i] = env_list[i];

	return envp;
}

// turns out i need this func
char** Response::makeArg()
{
	char **argv = new char*[3];
	argv[0] = strdup(this->_cgi_interpreter.c_str());
	argv[1] = strdup(this->_cgi_script_path.c_str());
	argv[2] = NULL;
	
	return argv;
}

int Response::buildCgi()
{
	int pipe_in[2];
	int pipe_out[2];

	if (pipe2(pipe_in, O_CLOEXEC) == -1)
		Logger::warn("DIAG500 pipe_in errno=" + std::string(std::strerror(errno))), throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	if (pipe2(pipe_out, O_CLOEXEC) == -1)
	{
		close(pipe_in[0]);
		close(pipe_in[1]);
		Logger::warn("DIAG500 pipe_out errno=" + std::string(std::strerror(errno))), throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	}

	std::size_t slash = this->_cgi_script_path.find_last_of('/');
	std::string script_dir = this->_cgi_script_path.substr(0, slash);

	pid_t pid = fork();
	if (pid == -1)
	{
		close(pipe_in[0]);
		close(pipe_in[1]);
		close(pipe_out[0]);
		close(pipe_out[1]);
		Logger::warn("DIAG500 fork errno=" + std::string(std::strerror(errno))), throw HTTP::Exception(HTTP::StatusCodes::INTERNAL_ERROR);
	}
	if (pid == 0)
	{
		dup2(pipe_in[0], STDIN_FILENO);
		dup2(pipe_out[1], STDOUT_FILENO);

		close(pipe_in[0]);
		close(pipe_in[1]);
		close(pipe_out[0]);
		close(pipe_out[1]);

		chdir(script_dir.c_str());

		char **argv = makeArg();
		char **envp = makeEnv();
		execve(this->_cgi_interpreter.c_str(), argv, envp);

		_exit(1);
	}
	close(pipe_in[0]);
	close(pipe_out[1]);

	fcntl(pipe_in[1], F_SETFL, O_NONBLOCK);
	fcntl(pipe_out[0], F_SETFL, O_NONBLOCK);

	this->_cgi_pid = pid;
	this->_cgi_stdin_fd = pipe_in[1];
	this->_cgi_stdout_fd = pipe_out[0];
	this->_cgi_last_activity = time(NULL);

	return 0;
}

/*	An idle timeout, not a deadline. Stamped at fork and refreshed by every
	successful read or write, so it measures how long the child has been silent.
	Measuring total run time instead killed CGIs that were streaming a large
	body perfectly well -- the tester's 20 concurrent 100 MB POSTs took longer
	than the 10 s budget and every one of them came back 504. After stdout hits
	EOF there is no I/O left to stamp, which is deliberate: a child that will
	not exit is then killed 10 s after it stopped talking. */
bool	Response::isCgiTimedOut(int timeout_seconds) const
{
	if (this->_cgi_pid == -1)
		return false;
	return (time(NULL) - this->_cgi_last_activity) >= timeout_seconds;
}

void	Response::abortCgi()
{
	closeCgiBodyFd();
	if (this->_cgi_pid != -1)
	{
		kill(this->_cgi_pid, SIGKILL);
		waitpid(this->_cgi_pid, NULL, 0);
		this->_cgi_pid = -1;
	}
	this->_cgi_stdin_fd = -1;
	this->_cgi_stdout_fd = -1;
	this->buildErrorResponse(HTTP::StatusCodes::GATEWAY_TIMEOUT);
}

/*	Returns false while the child still has to be reaped; the caller leaves the
	response parked and the event loop calls back. */
bool Response::finishCgi()
{
	int		status;
	pid_t	reaped = waitpid(this->_cgi_pid, &status, WNOHANG);

	/*	stdout hit EOF, but the child has not necessarily been scheduled to exit
		yet. Waiting for it here would stall every other connection this worker
		owns, so park the response instead. That retry is also what stops the
		child from lingering as a zombie -- the old one-shot WNOHANG simply
		dropped the pid when it lost this race, and nothing ever waited again. */
	if (reaped == 0)
	{
		this->_state = RESPONSE_CGI_REAPING;
		return false;
	}
	this->closeCgiBodyFd();
	this->_cgi_pid = -1;
	if (reaped > 0 && (!WIFEXITED(status) || WEXITSTATUS(status) != 0))
	{
		/*	This 500 is built, not thrown, so the event loop never sees it and it
			used to leave no trace at all. Say why the child failed. */
		std::stringstream ss_cgi;
		ss_cgi << "CGI " << this->_cgi_script_path << " failed: ";
		if (WIFSIGNALED(status))
			ss_cgi << "killed by signal " << WTERMSIG(status);
		else
			ss_cgi << "exit status " << WEXITSTATUS(status);
		Logger::warn(ss_cgi.str());
		this->buildErrorResponse(HTTP::StatusCodes::INTERNAL_ERROR);
		return true;
	}

	// ill accept the first one i see then
	std::size_t sep_crlf = this->_cgi_output_buffer.find("\r\n\r\n");
	std::size_t sep_lf = this->_cgi_output_buffer.find("\n\n");
	std::size_t sep = sep_crlf;
	std::size_t sep_len = 4;
	if (sep_crlf == std::string::npos && sep_lf == std::string::npos)
	{
		sep = std::string::npos;
		sep_len = 0;
	}
	else if (sep_crlf == std::string::npos ||
		(sep_lf != std::string::npos && sep_lf < sep_crlf))
	{
		sep = sep_lf;
		sep_len = 2;
	}

	std::string cgi_headers;

	/*	The child's output used to exist four times over at this point: the raw
		buffer, the substr into cgi_body, the copy into _body, and the append
		into _response_buffer -- 400 MB of live heap for a 100 MB response, and
		the memory pressure that created was a large part of why the server
		missed its own CGI deadline. erase() shuffles the bytes down in place,
		swap() is a pointer exchange, and getNextChunk() reads out of _body
		rather than copying it, so the body now exists exactly once. */
	if (sep != std::string::npos)
	{
		cgi_headers = this->_cgi_output_buffer.substr(0, sep);
		this->_cgi_output_buffer.erase(0, sep + sep_len);
	}
	this->_body.swap(this->_cgi_output_buffer);
	releaseBuffer(this->_cgi_output_buffer);
	this->_body_sent = 0;
	this->_status_code = HTTP::StatusCodes::OK;

	bool has_status = false;
	bool has_location = false;
	std::istringstream header_stream(cgi_headers);
	std::string header_line;
	while (std::getline(header_stream, header_line))
	{
		if (!header_line.empty() && header_line[header_line.length() - 1] == '\r')
			header_line = header_line.substr(0, header_line.length() - 1);
		if (header_line.empty())
			continue;
		std::size_t colon = header_line.find(':');
		if (colon == std::string::npos)
			continue;
		std::string key = header_line.substr(0, colon);
		std::size_t value_start = header_line.find_first_not_of(" \t", colon + 1);
		std::string value = (value_start == std::string::npos) ? "" : header_line.substr(value_start);
		if (key == "Content-type" || key == "content-type")
			key = "Content-Type";
		if (key == "Status" || key == "status")
		{
			int code = std::atoi(value.c_str());
			if (code >= 100 && code <= 599)
				this->_status_code = code;
			has_status = true;
			continue;
		}
		if (key == "Location" || key == "location")
			has_location = true;
		this->_headers[key] = value;
	}
	if (!has_status && has_location)
		this->_status_code = HTTP::StatusCodes::FOUND;
	if (this->_headers.find("Content-Type") == this->_headers.end())
		this->_headers["Content-Type"] = "text/html";

	std::stringstream ss_len;
	ss_len << this->_body.length();
	this->_headers["Content-Length"] = ss_len.str();

	buildHeaders();
	this->_state = RESPONSE_READY;
	return true;
}