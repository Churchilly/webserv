#include "Signal.hpp"

volatile sig_atomic_t Signal::fast_shutdown = 0;
volatile sig_atomic_t Signal::graceful_shutdown = 0;
volatile sig_atomic_t Signal::reopen_log_files = 0;

void Signal::handlerWorker(int sig)
{
	if (sig == SIGTERM || sig == SIGINT)
		fast_shutdown = 1;
	else if (sig == SIGQUIT)
		graceful_shutdown = 1;
	else if (sig == SIGUSR1)
		reopen_log_files = 1;
}

void Signal::initWorker(void)
{
	std::signal(SIGTERM, handlerWorker);
	std::signal(SIGINT, handlerWorker);
	std::signal(SIGQUIT, handlerWorker);
	std::signal(SIGUSR1, handlerWorker);
	std::signal(SIGPIPE, SIG_IGN);
}
#include <iostream>
void Signal::handlerMaster(int sig)
{
	if (sig == SIGTERM || sig == SIGINT)
		fast_shutdown = 1;
	else if (sig == SIGQUIT)
		graceful_shutdown = 1;
	else if (sig == SIGUSR1)
		reopen_log_files = 1;

	Master::forwardSignalToWorkers(sig);
}

void Signal::initMaster(void)
{
	std::signal(SIGTERM, handlerMaster);
	std::signal(SIGINT, handlerMaster);
	std::signal(SIGQUIT, handlerMaster);
	std::signal(SIGUSR1, handlerMaster);
	std::signal(SIGPIPE, SIG_IGN);
}


bool Signal::checkShutdown(void) { return fast_shutdown != 0; }

bool Signal::checkGracefulShutdown(void) { return graceful_shutdown != 0; }

bool Signal::checkReopenLogFiles(void) { return reopen_log_files != 0; }

void Signal::resetReopenLogFiles(void) { reopen_log_files = 0; }
