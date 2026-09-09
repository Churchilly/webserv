#ifndef MASTER_HPP
# define MASTER_HPP

# include <string>
# include <vector>
# include <sys/types.h>
# include "config/Config.hpp"
# include "core/Server.hpp"

class Master
{
private:
    Config						_config;
    Server						_server;
    int							_worker_count;
    static std::vector<pid_t>	_worker_pids;

    Master(const Master& other);
    Master& operator=(const Master& other);

    void    spawnWorkers(void);
    void    runWorkerLoop(int worker_id);
	static void removeWorkerPid(pid_t dead_pid);
public:
    Master(const std::string& config_file);
    ~Master(void);

    void    run(void);
	static void forwardSignalToWorkers(int signum);
};

#endif
