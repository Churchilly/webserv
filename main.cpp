#include <cstdlib>
#include <iostream>
#include "Server.hpp"
#include "Signal.hpp"
#include "config/Config.hpp"

/*	Top-level try-catch wrapper: https://github.com/sasvariagoston/SG2PS/blob/master/main.cpp
	its look dirty on first look but it is actually a good practice cuz we just want log exception and logging
	its mean we just need to use RAII and on cpp try-cach has zero overhead (if no exception)

	Sutter & Alexandrescu, C++ Coding Standards, Item 74:
	Code should not accept an error if it doesn't have the context to do something useful
	about that error. If a function isn't going to handle (or translate, or deliberately absorb)
	an error itself, it should allow or enable the error to propagate up to a caller who can
	handle it
*/ 
int main(int argc, char **argv)
{
	if (argc > 2) // 1-> default config | 2-> argv[1]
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
