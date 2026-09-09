#include "Signal.hpp"
#include "Logger.hpp"
#include <iostream>

volatile sig_atomic_t Signal::shutdown = 0;

void Signal::handlerWorker(int sig)
{
	if (sig == SIGTERM || sig == SIGINT || sig == SIGQUIT)
		shutdown = 1;
}

void Signal::initWorker(void)
{
	std::signal(SIGTERM, handlerWorker);
	std::signal(SIGINT, handlerWorker);
	std::signal(SIGQUIT, handlerWorker);
	std::signal(SIGUSR1, SIG_IGN);
	std::signal(SIGPIPE, SIG_IGN);
}

void Signal::handlerMaster(int sig)
{
	if (sig == SIGTERM || sig == SIGINT || sig == SIGQUIT)
		shutdown = 1;
	else if (sig == SIGUSR1)
	{
		std::cout << "[Master] Reopening log files..." << std::endl;
		Logger::reopen();
	}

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

bool Signal::checkShutdown(void) { return shutdown != 0; }
