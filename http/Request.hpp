#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>
# include <deque>
# include <vector>
# include <utility>
# include <cstddef>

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
		const std::size_t MAX_REQUEST_LINE = 8192;
		const std::size_t MAX_HEADER_COUNT = 100;
		const std::size_t MAX_HEADER_NAME_LENGTH = 256;
		const std::size_t MAX_HEADER_VALUE_LENGTH = 8192;
		const std::size_t MAX_HEADER_LINE = 8192;
		const std::size_t MAX_HEADERS_TOTAL = 65536;
		const std::size_t MAX_BODY_IN_MEMORY = 65536;
		const std::size_t MAX_BODY_SIZE = 1048576;
		const std::size_t MAX_UNPARSED_BUFFER = 65536;
		const std::size_t MAX_METHOD_LENGTH = 16;
		const std::size_t BUFFER_CLEANUP_THRESHOLD = 4096;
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

		std::size_t max_body_size;
		bool		limit_ready;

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

		int parseRequestLine(void);
		void validateMethod(void);
		void validateVersion(void);
		void parseURI(void);

		int parseHeaders(void);
		std::string parseHeaderName(const std::string& line, std::size_t colon_pos);
		void parseHeaderValue(const std::string& line, const std::string& name, std::size_t value_start, std::size_t value_end);
		ParseState getNextState(void);

		int parseBody(void);
		int parseChunkedBody(void);
		void runParseLoop(void);

	public:
		Request(void);
		~Request(void);

		void	init(std::size_t max_body_size);
		void	clear();

		bool	needsBodyLimit(void) const;
		void	resume(void);

		void	parse(const std::string &data);
		void	parse(const char *data, std::size_t size);

		const std::string& getMethod(void) const;
		const std::string& getUri(void) const;
		const std::string& getPath(void) const;
		const std::string& getQuery(void) const;
		const std::string& getVersion(void) const;
		const std::vector< std::pair<std::string, std::string> > &getHeaders(void) const;
		const std::string& getHeader(const std::string &key) const;
		std::string	getCookie(const std::string &name) const;
		const std::string& getBody(void) const;
		const std::string& getBodyFilePath(void) const;
		bool isBodyOnDisk(void) const;
		bool isComplete(void) const;
	};
}

#endif
