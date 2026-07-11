#include "Master.hpp"
#include "Signal.hpp"
#include "Server.hpp"
#include "Logger.hpp"
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>
#include <csignal>

std::vector<pid_t> Master::_worker_pids;

Master::Master(const std::string& config_file)
	: _config(Config::fromFile(config_file)), _server(_config), _worker_count(4) {}

Master::~Master(void) {}

// child
void Master::runWorkerLoop(int worker_id)
{
	try
	{
		Signal::initWorker(); 
		_server.initWorker();
		std::cout << "  [Worker]" << " Started. PID: " << worker_id << std::endl;
		_server.up();
		_server.down();
		std::cout << "  [Worker]" << " Shutting down gracefully. PID: " << worker_id << std::endl;
		throw Server::WorkerExitException();
	}
	catch(const Server::WorkerExitException& e)
	{
		throw ;
	}
	catch(const std::exception& e)
	{
		std::cerr << "  [Worker] PID: "  << worker_id << " FATAL ERROR: " << e.what() << std::endl;
		_server.down();
		throw ;
	}
}

void Master::spawnWorkers(void)
{
    for (int i = 0; i < _worker_count; ++i)
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            std::cerr << "[Master] Fork failed!" << std::endl;
            forwardSignalToWorkers(SIGTERM);
			// wait workers to down
			int status;
    		std::cout << "[Master] Shutdown sequence initiated. Waiting for workers..." << std::endl;
			while (waitpid(-1, &status, 0) > 0) {}
			throw ;
        }
        else if (pid == 0)
        {
            runWorkerLoop(getpid());
        }
        else
        {
            _worker_pids.push_back(pid);
        }
    }
}

void Master::run(void)
{
	Logger::init("logs/access.log", "logs/error.log"); 
	_server.initSockets();
	std::cout << "[Master] Started. PID: " << getpid() << std::endl;
	Signal::initMaster();
	spawnWorkers();
	int status;
	while (!Signal::checkShutdown())
	{
		pid_t dead_pid = waitpid(-1, &status, 0);

		if (dead_pid > 0 && !Signal::checkShutdown())
		{
			std::cerr << "[Master] Alert: Worker PID " << dead_pid << " died unexpectedly!" << std::endl;
			removeWorkerPid(dead_pid);
			std::cout << "[Master] Spawning replacement worker..." << std::endl;
			pid_t new_pid = fork();
			if (new_pid == 0)
				runWorkerLoop(getpid());
			else if (new_pid > 0)
				_worker_pids.push_back(new_pid);
			else // for this one im not sure test with low resource !!
				std::cerr << "[Master] CRITICAL: Failed to spawn replacement worker! (System low on resources?)" << std::endl;
		}
		if (Signal::checkReopenLogFiles())
		{
			std::cout << "[Master] Reopening log files..." << std::endl;
			Logger::reopen();
			forwardSignalToWorkers(SIGUSR1);
			Signal::resetReopenLogFiles();
		}
    }
    std::cout << "[Master] Shutdown sequence initiated. Waiting for workers..." << std::endl;
	forwardSignalToWorkers(2);
    while (waitpid(-1, &status, 0) > 0) {}
    std::cout << "[Master] All processes terminated. Goodbye." << std::endl;
}

void Master::forwardSignalToWorkers(int signum)
{
	for (size_t i = 0; i < _worker_pids.size(); ++i)
		kill(_worker_pids[i], signum);
}

void Master::removeWorkerPid(pid_t dead_pid)
{
	for (std::vector<pid_t>::iterator it = _worker_pids.begin(); it != _worker_pids.end(); ++it)
	{
		if (*it == dead_pid) {
			_worker_pids.erase(it);
			break;
		}
	}
}