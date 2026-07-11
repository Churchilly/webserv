#ifndef LOGGER_HPP
# define LOGGER_HPP

# include <string>
# include <fstream>

class Logger
{
	public:
		enum Level { DEBUG, INFO, WARN, ERROR };

		static void debug(const std::string& msg);
		static void info(const std::string& msg);
		static void warn(const std::string& msg);
		static void error(const std::string& msg);

		static void setLevel(Level level);
        
		static void init(const std::string& access_file, const std::string& error_file);
		static void reopen(void);
		static void close(void);

	private:
		static Level _level;
        
		static std::string   _access_file_path;
		static std::string   _error_file_path;
		static std::ofstream _access_stream;
		static std::ofstream _error_stream;

		static void         log(Level level, const std::string& msg);
		static const char*  levelStr(Level level);
		static std::string  timestamp();

		Logger();
		Logger(const Logger&);
		Logger& operator=(const Logger&);
};

#endif
