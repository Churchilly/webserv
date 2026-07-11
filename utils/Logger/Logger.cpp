#include "Logger.hpp"
#include <iostream>
#include <ctime>

Logger::Level Logger::_level = Logger::INFO;
std::string   Logger::_access_file_path = "";
std::string   Logger::_error_file_path = "";
std::ofstream Logger::_access_stream;
std::ofstream Logger::_error_stream;

void Logger::setLevel(Level level) { _level = level; }

void Logger::init(const std::string& access_file, const std::string& error_file)
{
	_access_file_path = access_file;
	_error_file_path = error_file;
	reopen();
}

// for SIGUSR1 or first opening
void Logger::reopen(void)
{
	if (_access_stream.is_open())
		_access_stream.close();
	if (_error_stream.is_open())
		_error_stream.close();

	if (!_access_file_path.empty())
	{
		_access_stream.open(_access_file_path.c_str(), std::ios::out | std::ios::app);
		if (!_access_stream.is_open())
			std::cerr << "[Logger] FATAL: Cannot open access log file: " << _access_file_path << std::endl;
	}
    
	if (!_error_file_path.empty())
	{
		_error_stream.open(_error_file_path.c_str(), std::ios::out | std::ios::app);
		if (!_error_stream.is_open())
			std::cerr << "[Logger] FATAL: Cannot open error log file: " << _error_file_path << std::endl;
	}
}

void Logger::close(void)
{
	if (_access_stream.is_open())
		_access_stream.close();
	if (_error_stream.is_open())
		_error_stream.close();
}

void Logger::debug(const std::string& msg) { log(DEBUG, msg); }
void Logger::info(const std::string& msg)  { log(INFO,  msg); }
void Logger::warn(const std::string& msg)  { log(WARN,  msg); }
void Logger::error(const std::string& msg) { log(ERROR, msg); }

void Logger::log(Level level, const std::string& msg) 
{
	if (level < _level)
		return;

	std::string time_str = timestamp();
	std::string log_msg = time_str + " [" + levelStr(level) + "] " + msg + "\n";

	if (level >= WARN) 
	{
		if (_error_stream.is_open())
			_error_stream << log_msg << std::flush;
		std::cerr << log_msg << std::flush; 
	}
	else 
	{
		if (_access_stream.is_open())
			_access_stream << log_msg << std::flush;
		std::cout << log_msg << std::flush;
	}
}

const char* Logger::levelStr(Level level)
{
	switch (level)
	{
		case DEBUG: return "DEBUG";
		case INFO:  return "INFO";
		case WARN:  return "WARN";
		case ERROR: return "ERROR";
	}
	return "UNKNOWN";
}

std::string Logger::timestamp()
{
	std::time_t now = std::time(NULL);
	char        buf[20];

	std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
	return std::string(buf);
}
