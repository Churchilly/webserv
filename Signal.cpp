#include "Signal.hpp"

volatile sig_atomic_t Signal::fast_shutdown = 0;
volatile sig_atomic_t Signal::graceful_shutdown = 0;
volatile sig_atomic_t Signal::reopen_log_files = 0;

void Signal::handler(int sig)
{
	if (sig == SIGTERM || sig == SIGINT)
		fast_shutdown = 1;
	else if (sig == SIGQUIT)
		graceful_shutdown = 1;
	else if (sig == SIGUSR1)
		reopen_log_files = 1;
}

void Signal::init(void)
{
	std::signal(SIGTERM, handler);
	std::signal(SIGINT, handler);
	std::signal(SIGQUIT, handler);
	std::signal(SIGUSR1, handler);
	std::signal(SIGPIPE, SIG_IGN);
}

bool Signal::checkShutdown(void) { return fast_shutdown != 0; }

bool Signal::checkGracefulShutdown(void) { return graceful_shutdown != 0; }

bool Signal::checkReopenLogFiles(void) { return reopen_log_files != 0; }

void Signal::resetReopenLogFiles(void) { reopen_log_files = 0; }
