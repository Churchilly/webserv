#ifndef SCOPEGUARD_HPP
# define SCOPEGUARD_HPP

# include <cstddef>

template <typename T>
class DeleteSingle { public: void operator()(T ptr) { delete ptr; }};

template <typename T>
class DeleteArray { public: void operator()(T ptr) { delete[] ptr; }};


template <typename T, typename Deleter = DeleteSingle<T> >
class ScopeGuard;

template <typename T, typename Deleter>
class ScopeGuard<T*, Deleter>
{
    private:
        T*   _ptr;
        Deleter _deleter;

        ScopeGuard(const ScopeGuard& other);
        ScopeGuard& operator=(const ScopeGuard& other);

    public:
        ScopeGuard() : _ptr(NULL) {}
        ScopeGuard(T* ptr) : _ptr(ptr) {}

        T* operator->() const { return _ptr; }
        T* release() { T* temp = _ptr; _ptr = NULL; return temp; }
        T* get() const { return _ptr; }

        ~ScopeGuard() {
                _deleter(_ptr);
        }
};

#endif
