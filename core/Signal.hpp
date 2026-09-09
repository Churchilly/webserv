#ifndef SIGNAL_HPP
# define SIGNAL_HPP

# include <csignal>
# include "Master.hpp"

class Signal
{
private:
	static volatile sig_atomic_t	shutdown;

	Signal(void);
	Signal(const Signal &);
	Signal	&operator=(const Signal &);
	~Signal(void);

	static void	handlerWorker(int sig);
	static void	handlerMaster(int sig);
public:
	static void initWorker();
	static void initMaster();

	static bool	checkShutdown();
};

#endif
