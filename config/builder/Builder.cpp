#include "Builder.hpp"
#include "ServerBuilder.hpp"

Builder::Builder() {}

Builder::~Builder() {}

Config	Builder::build(Directive *root) {
	Config	config;

	const std::vector<Directive*>& children = root->getChildren();
	for (std::size_t i = 0; i < children.size(); ++i) {
        config.addServer(ServerBuilder().build(children[i]));
	}
	return config;
}
