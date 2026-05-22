#ifndef SERVERBUILDER_HPP
# define SERVERBUILDER_HPP

# include "../ServerConfig.hpp"
# include "../parser/Directive.hpp"

class ServerBuilder
{
	private:
		ServerConfig	_server;

		void	applyListen(const Directive* directive);
		void	applyClientMaxBodySize(const Directive* directive);
		void	applyRoute(const Directive* directive);
		void	applyErrorBlock(const Directive* directive);

		ServerBuilder(const ServerBuilder& other);
		ServerBuilder&	operator=(const ServerBuilder& other);

	public:
		ServerBuilder();
		~ServerBuilder();

		ServerConfig	build(const Directive* directive);
};

#endif
