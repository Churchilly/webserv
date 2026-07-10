#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <vector>
# include "ServerConfig.hpp"
# include "../utils/Exception/BaseException.hpp"

class Config
{
	private:
		std::vector<ServerConfig> _servers;

	public:
		Config();
		Config(const Config& other);
		Config& operator=(const Config& other);

		static Config	fromFile(const std::string& path);

		const std::vector<ServerConfig>& getServers() const;
		void addServer(const ServerConfig& server);

		~Config();

		class ConfigException : public BaseException {
			public:
				ConfigException(const std::string& msg, std::size_t line)
					: BaseException(msg, line) {}
				~ConfigException() throw() {}
		};
};

#endif
