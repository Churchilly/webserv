#ifndef SCOPEGUARD_HPP
# define SCOPEGUARD_HPP

# include <cstddef>

template <typename T>
class ScopeGuard;

/* resource: https://www.notion.so/generic-programming-exception-safe-code-clean-361ca004d8bc805c8d0cdfcb007e8db7?source=copy_link*/
template <typename T>
class ScopeGuard<T*>
{
    private:
        T*   ptr;

        ScopeGuard(const ScopeGuard& other) : ptr(NULL) { (void)other; }
        ScopeGuard& operator=(const ScopeGuard& other) { delete ptr; ptr = NULL; (void)other; return *this; }

    public:
        ScopeGuard() : ptr(NULL) {}
        ScopeGuard(T* ptr) : ptr(ptr) {}

        T* operator->() const { return ptr; }
        T* release() { T* temp = ptr; ptr = NULL; return temp; }

        ~ScopeGuard() {
                delete ptr;
        }
};

#endif