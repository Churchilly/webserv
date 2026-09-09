#include <cstdlib>
#include <iostream>
#include "Server.hpp"
#include "Signal.hpp"
#include "config/Config.hpp"

int main(int argc, char **argv)
{
	if (argc > 2)
	{
		std::cerr << "Usage: " << argv[0] << " [config_file]" << std::endl;
		return (1);
	}
	std::string config_file;
	if (argc == 2) config_file = argv[1];
	else config_file = "conf/default.conf";

	try
	{
		Master webserv(config_file);
		webserv.run();
	}
	catch (const Server::WorkerExitException& e)
	{
		return (0);
	}
	catch(const std::exception& e)
	{
		std::cerr << "[Error] Webserv crashed: " << e.what() << std::endl;
		return (1);
	}
}
