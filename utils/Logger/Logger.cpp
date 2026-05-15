#include "Logger.hpp"
#include <iostream>
#include <ctime>

Logger::Level Logger::_level = Logger::DEBUG;

void Logger::setLevel(Level level) { _level = level; }

void Logger::debug(const std::string& msg) { log(DEBUG, msg); }
void Logger::info(const std::string& msg)  { log(INFO,  msg); }
void Logger::warn(const std::string& msg)  { log(WARN,  msg); }
void Logger::error(const std::string& msg) { log(ERROR, msg); }

void Logger::log(Level level, const std::string& msg) {
	if (level < _level)
		return;

	std::ostream& out = (level >= WARN) ? std::cerr : std::cout;
	out << timestamp() << " [" << levelStr(level) << "] " << msg << "\n";
}

const char* Logger::levelStr(Level level) {
	switch (level) {
		case DEBUG: return "DEBUG";
		case INFO:  return "INFO";
		case WARN:  return "WARN";
		case ERROR: return "ERROR";
	}
	return "UNKNOWN";
}

std::string Logger::timestamp() {
	std::time_t now = std::time(NULL);
	char        buf[20];

	std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
	return std::string(buf);
}
