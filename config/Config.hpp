#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <vector>
# include "ServerConfig.hpp"

class Config
{
	private:
		std::vector<ServerConfig> _servers;

	public:
		Config();
		Config(const std::string conf); // implementation needed
		Config(const Config& other);
		Config& operator=(const Config& other);

		const std::vector<ServerConfig>& getServers() const;
		void addServer(const ServerConfig& server);

		~Config();
};

#endif
