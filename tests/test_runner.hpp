#ifndef TEST_RUNNER_HPP
# define TEST_RUNNER_HPP

# include <iostream>
# include <cstdlib>
# include <string>

// Internal counters (file-scope, one TU per test binary)
static int  _g_pass = 0;
static int  _g_fail = 0;
static bool _g_cur_fail = false;

typedef void (*TestFn)(void);

static void _run_test(const char* name, TestFn fn)
{
	_g_cur_fail = false;
	std::cout << "  [ ] " << name;
	std::cout.flush();
	fn();
	if (!_g_cur_fail) {
		std::cout << "\r  [+] " << name << "\n";
		++_g_pass;
	} else {
		std::cout << "\r  [F] " << name << "\n";
		++_g_fail;
	}
}

static int test_summary()
{
	std::cout << "\n";
	if (_g_fail == 0)
		std::cout << "PASS  " << _g_pass << " tests\n";
	else
		std::cout << _g_pass << " passed, " << _g_fail << " FAILED\n";
	return (_g_fail > 0 ? 1 : 0);
}

// ---- Public macros ---------------------------------------------------------

#define RUN(fn) _run_test(#fn, &fn)

#define ASSERT_TRUE(expr) \
	do { if (!(expr)) { \
		std::cerr << "    FAIL: " #expr " [" __FILE__ ":" << __LINE__ << "]\n"; \
		_g_cur_fail = true; return; } } while (0)

#define ASSERT_FALSE(expr) ASSERT_TRUE(!(expr))

#define ASSERT_EQ(a, b) \
	do { if (!((a) == (b))) { \
		std::cerr << "    FAIL: " #a " != " #b " [" __FILE__ ":" << __LINE__ << "]\n"; \
		_g_cur_fail = true; return; } } while (0)

#define ASSERT_THROW(expr, ExcType) \
	do { bool _threw_ = false; \
		try { expr; } \
		catch (const ExcType&) { _threw_ = true; } \
		catch (...) {} \
		if (!_threw_) { \
			std::cerr << "    FAIL: expected " #ExcType " [" __FILE__ ":" << __LINE__ << "]\n"; \
			_g_cur_fail = true; return; } } while (0)

#define ASSERT_NO_THROW(expr) \
	do { try { expr; } \
		catch (const std::exception& _e_) { \
			std::cerr << "    FAIL: unexpected throw: " << _e_.what() \
			          << " [" __FILE__ ":" << __LINE__ << "]\n"; \
			_g_cur_fail = true; return; } \
		catch (...) { \
			std::cerr << "    FAIL: unexpected throw [" __FILE__ ":" << __LINE__ << "]\n"; \
			_g_cur_fail = true; return; } } while (0)

#endif
