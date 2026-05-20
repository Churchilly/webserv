#ifndef OPTIONAL_HPP
# define OPTIONAL_HPP

// https://en.cppreference.com/cpp/utility/optional
template <typename T>
class Optional
{
	bool _has;
	T    _value;

	public:
		Optional() : _has(false), _value() {}
		Optional(const T& v) : _has(true), _value(v) {}

		bool        has()   const { return _has; }
		const T&    get()   const { return _value; }
		
		void        set(const T& v) { _has = true; _value = v; }
		void        reset() { _has = false; _value = T(); }
		
		T&			mutate() { _has = true; return _value; }
};

#endif