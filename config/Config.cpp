#include <fstream>
#include "Config.hpp"
#include "parser/Parser.hpp"
#include "builder/Builder.hpp"
#include "../utils/ScopeGuard/ScopeGuard.hpp"

Config::Config() : _servers() {}

Config	Config::fromFile(const std::string& path) {
	std::ifstream input(path.c_str());
	if (!input.is_open()) {
		throw ConfigException("cannot open config file: " + path, 0);
	}

	Parser parser(input);
	ScopeGuard<Directive*> root(parser.parse());

	return Builder().build(root.get());
}

Config::Config(const Config& other) : _servers(other._servers) {}

Config& Config::operator=(const Config& other) {
	if (this != &other) {
		_servers = other._servers;
	}
	return *this;
}

Config::~Config() {}

const std::vector<ServerConfig>& Config::getServers() const { return _servers; }

void Config::addServer(const ServerConfig& server) { _servers.push_back(server); }
