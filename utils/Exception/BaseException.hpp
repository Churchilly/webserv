#ifndef BASE_EXCEPTION_HPP
# define BASE_EXCEPTION_HPP

# include <exception>
# include <string>
# include <cstddef>

class BaseException : public std::exception {
    private:
        std::string _msg;
        std::size_t _line;

    public:
        BaseException(const std::string& msg, std::size_t line);

        virtual const char* what()    const throw();
        const std::string&  message() const;
        std::size_t         line()    const;

        virtual ~BaseException() throw();
};

#endif
