#include "BaseException.hpp"

BaseException::BaseException(const std::string& msg, std::size_t line)
    : _msg(msg), _line(line) {}

const char*        BaseException::what()    const throw() { return _msg.c_str(); }
const std::string& BaseException::message() const         { return _msg; }
std::size_t        BaseException::line()    const         { return _line; }

BaseException::~BaseException() throw() {}
