#include "../test_runner.hpp"
#include "../../config/parser/Parser.hpp"
#include "../../config/builder/Builder.hpp"
#include <sstream>
#include <string>

/*	Value-level checks live in the builders: building IS the validation.
	Each test feeds a structurally valid config (the parser guarantees that)
	and expects the builder to accept or reject the *values*. */

namespace {
	struct TreeHolder {
		Directive*	root;

		TreeHolder(Directive* r) : root(r) {}
		~TreeHolder() { delete root; }

		private:
			TreeHolder(const TreeHolder&);
			TreeHolder&	operator=(const TreeHolder&);
	};

	Config	buildFrom(const std::string& source) {
		std::istringstream input(source);
		Parser parser(input);

		TreeHolder tree(parser.parse());
		return Builder().build(tree.root);
	}
}

// ============================================================================
// HAPPY PATH
// ============================================================================

static void builder_kit_builds_minimal_server()
{
	Config config = buildFrom("server { listen 127.0.0.1:8080; }");

	ASSERT_EQ(config.getServers().size(), (std::size_t)1);
	ASSERT_EQ(config.getServers()[0].getListens().size(), (std::size_t)1);
	ASSERT_EQ(config.getServers()[0].getListens()[0].port, (std::size_t)8080);
	ASSERT_EQ(config.getServers()[0].getListens()[0].ipv4, std::string("127.0.0.1"));
}

static void builder_kit_rejects_listen_without_address()
{
	ASSERT_THROW(buildFrom("server { listen 8080; }"), Builder::BuilderException);
}

static void builder_kit_builds_full_config()
{
	Config config = buildFrom(
		"server {\n"
		"listen 127.0.0.1:8080;\n"
		"client_max_body_size 2097152;\n"
		"error { status 404 /errors/404.html; }\n"
		"route / {\n"
		"alias /var/www/html;\n"
		"autoindex off;\n"
		"index index.html;\n"
		"allow_methods GET POST;\n"
		"}\n"
		"route /scripts {\n"
		"cgi_pass .php /usr/bin/php-cgi;\n"
		"}\n"
		"}\n"
	);

	const ServerConfig& server = config.getServers()[0];

	ASSERT_EQ(server.getClientMaxBodySize(), (std::size_t)2097152);
	ASSERT_TRUE(server.findErrorPage(404).has());
	ASSERT_EQ(server.getRoutes().size(), (std::size_t)2);
	ASSERT_EQ(server.getRoutes()[0].getPath(), std::string("/"));
	ASSERT_FALSE(server.getRoutes()[0].getAutoindex());
	ASSERT_TRUE(server.getRoutes()[0].isMethodAllowed("GET"));
	ASSERT_FALSE(server.getRoutes()[0].isMethodAllowed("DELETE"));
	ASSERT_TRUE(server.getRoutes()[1].findCgi(".php").has());
}

static void builder_kit_builds_redirect()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; route /old { redirect 301 /new; } }");

	const RouteConfig& route = config.getServers()[0].getRoutes()[0];

	ASSERT_TRUE(route.getRedirect().has());
	ASSERT_EQ(route.getRedirect().get().status, 301);
	ASSERT_EQ(route.getRedirect().get().url, std::string("/new"));
}

// ============================================================================
// SAD PATH — value checks
// ============================================================================

static void builder_kit_rejects_port_out_of_range()
{
	ASSERT_THROW(buildFrom("server { listen 127.0.0.1:99999; }"), Builder::BuilderException);
}

static void builder_kit_rejects_non_numeric_port()
{
	ASSERT_THROW(buildFrom("server { listen 127.0.0.1:http; }"), Builder::BuilderException);
}

static void builder_kit_rejects_invalid_ip()
{
	ASSERT_THROW(buildFrom("server { listen 999.0.0.1:8080; }"), Builder::BuilderException);
}

static void builder_kit_rejects_autoindex_invalid_value()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { autoindex yes; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_upload_enable_invalid_value()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { upload_enable maybe; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_unknown_method()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { allow_methods GET PUT; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_cgi_extension_without_dot()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { cgi_pass php /usr/bin/php-cgi; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_status_out_of_range()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; error { status 200 /ok.html; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_status_non_numeric()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; error { status abc /err.html; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_redirect_invalid_status()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /old { redirect 200 /new; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_body_size_non_numeric()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size big; }"),
		Builder::BuilderException);
}

// ============================================================================
// END TO END — file -> Parser -> Builder -> Config
// ============================================================================

static void config_kit_builds_from_default_conf()
{
	Config config = Config::fromFile("conf/default.conf");

	ASSERT_EQ(config.getServers().size(), (std::size_t)1);
	ASSERT_EQ(config.getServers()[0].getListens()[0].port, (std::size_t)8080);
	ASSERT_EQ(config.getServers()[0].getRoutes().size(), (std::size_t)3);
	ASSERT_TRUE(config.getServers()[0].findErrorPage(502).has());
}

static void config_kit_rejects_missing_file()
{
	ASSERT_THROW(Config::fromFile("conf/no_such_file.conf"), Config::ConfigException);
}

// ---- main ------------------------------------------------------------------

int main()
{
	std::cout << "=== Builder Test Kit ===\n";

	RUN(builder_kit_builds_minimal_server);
	RUN(builder_kit_builds_full_config);
	RUN(builder_kit_builds_redirect);

	RUN(builder_kit_rejects_listen_without_address);
	RUN(builder_kit_rejects_port_out_of_range);
	RUN(builder_kit_rejects_non_numeric_port);
	RUN(builder_kit_rejects_invalid_ip);
	RUN(builder_kit_rejects_autoindex_invalid_value);
	RUN(builder_kit_rejects_upload_enable_invalid_value);
	RUN(builder_kit_rejects_unknown_method);
	RUN(builder_kit_rejects_cgi_extension_without_dot);
	RUN(builder_kit_rejects_status_out_of_range);
	RUN(builder_kit_rejects_status_non_numeric);
	RUN(builder_kit_rejects_redirect_invalid_status);
	RUN(builder_kit_rejects_body_size_non_numeric);

	// end to end
	RUN(config_kit_builds_from_default_conf);
	RUN(config_kit_rejects_missing_file);

	return test_summary();
}
