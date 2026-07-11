#ifndef REQUEST_HPP
# define REQUEST_HPP

// NOTE: File-backed request bodies must never be loaded back into std::string.
// Consumers such as CGI or response generation should check isBodyOnDisk()
// and use getBodyFilePath() with open()/dup2() instead.


// https://datatracker.ietf.org/doc/html/rfc7230#section-3
/*
	need to check states
	chucked data transfer? (7230-section 4)
	https://github.com/nginx/nginx/blob/master/src/http/ngx_http_parse.c -> chucked parser starts line 2201

	parsing strategy:
	socket -> read raw data
	lexer -> checks if raw data is meaningful and not too long - if it is go parser - if not go socket
	parser -> parse the data 
	validation -> lexer or parser ?
	http parser syntax standart -> https://datatracker.ietf.org/doc/html/rfc7230

	*supported HTTP methods:
		- GET:     Retrieve resource (safe, idempotent)
		- POST:    Submit/create resource (unsafe, non-idempotent)
		- DELETE:  Remove resource (unsafe, idempotent)
		- PUT:     Replace/update resource (unsafe, idempotent) - RESTful completeness
		- HEAD:    Like GET but no body (safe, idempotent) - optimization
		- OPTIONS: Query allowed methods (safe, idempotent) - CORS support
		- TRACE:   Echo request back (safe, idempotent) - educational/demonstration
		           Note: TRACE disabled in production (XST security concern)

	*request line:
		-method (must be uppercase & max len 16)
		-request target have 4 form check rfc7230 section 5.3 for info
		-> we will use only origin and absolute form
		- http version HTTP/1.0 & HTTP/1.1
	*header:
		-case-insensitive, no spaces, ascii printable except ':'
		->':' is colon seperator
		-optional whitespace
		-> ends with \r\n
	*body check secton 3.3 (also 4.1 for chunked) 
*/
# include <string>
# include <deque>
# include <vector>
# include <utility>
# include <cstddef>

#include <iostream> // delete this after debug!

namespace HTTP
{
	struct RequestInputChunk
	{
		std::vector<char> data;
		std::size_t offset;
		RequestInputChunk(void) : offset(0) {}
	};

	namespace Limits
	{
		const std::size_t MAX_REQUEST_LINE = 8192;            // 8 KB
		const std::size_t MAX_HEADER_COUNT = 100;
		const std::size_t MAX_HEADER_NAME_LENGTH = 256;
		const std::size_t MAX_HEADER_VALUE_LENGTH = 8192;     // 8 KB
		const std::size_t MAX_HEADER_LINE = 8192;             // 8 KB
		const std::size_t MAX_HEADERS_TOTAL = 65536;          // 64 KB
		const std::size_t MAX_BODY_IN_MEMORY = 65536;         // 64 KB
		const std::size_t MAX_BODY_SIZE = 1048576;            // 1 MB
		const std::size_t MAX_UNPARSED_BUFFER = 65536;        // 64 KB
		const std::size_t MAX_METHOD_LENGTH = 16;
		const std::size_t BUFFER_CLEANUP_THRESHOLD = 4096;    // 4KB
	}

	class Request
	{
	private:
		enum ParseState
		{
			PARSE_REQUEST_LINE,
			PARSE_HEADERS,
			PARSE_BODY,
			PARSE_CHUNKED_BODY,
			DONE
		};
		enum ChunkState
		{
			CHUNK_SIZE,
			CHUNK_DATA,
			CHUNK_CRLF,
			CHUNK_TRAILER
		};
		ChunkState  chunk_state;
		std::size_t current_chunk_size;
		std::size_t current_chunk_bytes_read;
	
		ParseState state;
		std::deque<RequestInputChunk> input_chunks;
		std::size_t input_size;
		std::size_t header_search_offset;

		std::string	method;
		std::string uri;
		std::string path;
		std::string query;
		std::string version;
		std::vector< std::pair<std::string, std::string> > headers;
		mutable std::string body;
		std::string body_file_path;
		int body_fd;
		std::size_t body_expected;
		std::size_t body_received;
		bool body_on_disk;

		std::size_t headers_total_size;
		std::size_t header_count;

		void resetBodyStorage(void);
		void closeBodyFile(void);
		void openBodyFile(void);
		void appendBodyData(const char *data, std::size_t size);
		void appendInput(const char *data, std::size_t size);
		int readLine(std::string &line, std::size_t max_length);
		int consumeInput(std::size_t size);
		std::size_t peekInputSize(void) const;
		char peekInputChar(std::size_t offset) const;
		std::vector< std::pair<std::string, std::string> >::iterator findHeader(const std::string& key);
		std::vector< std::pair<std::string, std::string> >::const_iterator findHeader(const std::string& key) const;
		Request(const Request &other);
		Request &operator=(const Request &other);
		// parse funcs ret 1 if need more data 0 -> complete
		// request line
		int parseRequestLine(void);
		void validateMethod(void);
		void validateVersion(void);
		void parseURI(void);
		// header
		int parseHeaders(void);
		std::string parseHeaderName(const std::string& line, std::size_t colon_pos);
		void parseHeaderValue(const std::string& line, const std::string& name, std::size_t value_start, std::size_t value_end);
		ParseState getNextState(void);

		// body
		int parseBody(void);
		int parseChunkedBody(void);

	public:
		Request(void);
		~Request(void);

		void parse(const std::string &data);
		void parse(const char *data, std::size_t size);

		const std::string& getMethod(void) const;
		const std::string& getPath(void) const;
		const std::string& getQuery(void) const;
		const std::string& getVersion(void) const;
		const std::string& getHeader(const std::string &key) const;
		const std::string& getBody(void) const;
		const std::string& getBodyFilePath(void) const;
		bool isBodyOnDisk(void) const;
		bool isComplete(void) const;

		void	clear();

		void debugDump() const
		{
			std::cout << "\n=== [DEBUG] HTTP REQUEST DUMP ===" << std::endl;
			//Request Line
			std::cout << "Method  : " << (method.empty() ? "N/A" : method) << std::endl;
			std::cout << "URI     : " << (uri.empty() ? "N/A" : uri) << std::endl;
			std::cout << "Path    : " << (path.empty() ? "N/A" : path) << std::endl;
			std::cout << "Query   : " << (query.empty() ? "N/A" : query) << std::endl;
			std::cout << "Version : " << (version.empty() ? "N/A" : version) << std::endl;
			// Headers
			std::cout << "Headers (" << header_count << "):" << std::endl;
			for (std::size_t i = 0; i < headers.size(); ++i)
				std::cout << "  [" << headers[i].first << "] : [" << headers[i].second << "]" << std::endl;
			// Body State
			std::cout << "Body Type    : " << (state == PARSE_CHUNKED_BODY || chunk_state != CHUNK_SIZE ? "Chunked" : "Content-Length") << std::endl;
			std::cout << "Body Loc     : " << (body_on_disk ? "Disk File" : "Memory") << std::endl;
			std::cout << "Body Expected: " << body_expected << " bytes" << std::endl;
			std::cout << "Body Received: " << body_received << " bytes" << std::endl;
			if (!body_on_disk && !body.empty() && body_received < 1024)
				std::cout << "Body Preview :\n" << body << std::endl;
			else if (body_on_disk)
				std::cout << "Body File    : " << body_file_path << " (FD: " << body_fd << ")" << std::endl;
			std::cout << "=================================\n" << std::endl;
		}
	};
}



#endif
