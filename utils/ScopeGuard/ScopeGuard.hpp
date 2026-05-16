#ifndef SCOPEGUARD_HPP
# define SCOPEGUARD_HPP

# include <cstddef>

template <typename T>
class DeleteSingle { public: void operator()(T *ptr) { delete ptr; }};

template <typename T>
class DeleteArray { public: void operator()(T* ptr) { delete[] ptr; }};


template <typename T, typename Deleter = DeleteSingle<T> >
class ScopeGuard;

/* resource: https://web-archive.notion.site/generic-programming-exception-safe-code-clean-361ca004d8bc805c8d0cdfcb007e8db7 */
template <typename T, typename Deleter>
class ScopeGuard<T*, Deleter>
{
    private:
        T*   _ptr;
        Deleter _deleter;

        ScopeGuard(const ScopeGuard& other) : _ptr(NULL), _deleter() { (void)other; }
        ScopeGuard& operator=(const ScopeGuard& other) { _deleter(_ptr); _ptr = NULL; (void)other; return *this; }

    public:
        ScopeGuard() : _ptr(NULL) {}
        ScopeGuard(T* ptr) : _ptr(ptr) {}

        T* operator->() const { return _ptr; }
        T* release() { T* temp = _ptr; _ptr = NULL; return temp; }
        T* get() const { return _ptr; }

        ~ScopeGuard() {
                _deleter(ptr);
        }
};

#endif