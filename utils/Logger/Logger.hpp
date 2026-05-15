#ifndef LOGGER_HPP
# define LOGGER_HPP

# include <string>
# include <sstream>

class Logger {
	public:
		enum Level { DEBUG, INFO, WARN, ERROR };

		static void debug(const std::string& msg);
		static void info(const std::string& msg);
		static void warn(const std::string& msg);
		static void error(const std::string& msg);

		static void setLevel(Level level);

	private:
		static Level _level;

		static void        log(Level level, const std::string& msg);
		static const char* levelStr(Level level);
		static std::string timestamp();

		Logger();
		Logger(const Logger&);
		Logger& operator=(const Logger&);
};

#endif
