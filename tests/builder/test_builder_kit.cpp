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

static void builder_kit_rejects_upload_enable_without_store()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { upload_enable on; } }"),
		Builder::BuilderException);
}

static void builder_kit_accepts_upload_enable_with_store_in_any_order()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; route /a { upload_store /tmp/up; upload_enable on; } }");

	const RouteConfig& route = config.getServers()[0].getRoutes()[0];
	ASSERT_EQ(route.getUploadEnable(), true);
	ASSERT_EQ(route.getUploadStore().get(), std::string("/tmp/up"));
}

static void builder_kit_rejects_empty_upload_store()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { upload_store \"\"; } }"),
		Builder::BuilderException);
}

// A route path is what matchRouteLength() indexes into at request time, so an
// empty path is not merely useless: RouteConfig::matchRouteLength reads
// _path[_path.length() - 1], i.e. _path[npos], on every request.
static void builder_kit_rejects_empty_route_path()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route \"\" { alias /var/www; } }"),
		Builder::BuilderException);
}

// A path that does not start with '/' can never match a request target,
// so it would be a silently dead route.
static void builder_kit_rejects_route_path_without_leading_slash()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route foo { alias /var/www; } }"),
		Builder::BuilderException);
}

static void builder_kit_accepts_absolute_route_path()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; route /foo/bar { alias /var/www; } }");

	ASSERT_EQ(config.getServers()[0].getRoutes()[0].getPath(), std::string("/foo/bar"));
}

// Only the first route holding a path is ever reachable (matchRoute keeps the
// first longest match), so a duplicate is rejected like nginx rejects a
// duplicate location.
static void builder_kit_rejects_duplicate_route_path()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { alias /x; } route /a { alias /y; } }"),
		Builder::BuilderException);
}

// The paths are per server: the same path in a second server is fine.
static void builder_kit_accepts_same_route_path_in_another_server()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; route /a { alias /x; } }\n"
		"server { listen 127.0.0.1:8081; route /a { alias /y; } }\n");

	ASSERT_EQ(config.getServers().size(), (std::size_t)2);
	ASSERT_EQ(config.getServers()[1].getRoutes()[0].getAlias().get(), std::string("/y"));
}

// An empty value sets the Optional instead of leaving it unset, so the route
// would take the alias/index branch with nothing in it. Leaving the directive
// out is the way to say "none".
static void builder_kit_rejects_empty_alias()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { alias \"\"; } }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_empty_index()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /a { index \"\"; } }"),
		Builder::BuilderException);
}

// Omitting them is still fine: both stay unset.
static void builder_kit_accepts_route_without_alias_or_index()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; route /a { autoindex on; } }");

	const RouteConfig& route = config.getServers()[0].getRoutes()[0];
	ASSERT_FALSE(route.getAlias().has());
	ASSERT_FALSE(route.getIndex().has());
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

static void builder_kit_rejects_redirect_non_3xx_status()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /old { redirect 500 /new; } }"),
		Builder::BuilderException);
}

// 308 is a redirect nginx would accept, but HTTP::Status has no reason phrase
// for it, so the builder rejects it rather than emitting "308 I'm a teapot".
static void builder_kit_rejects_redirect_unsupported_3xx_status()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route /old { redirect 308 /new; } }"),
		Builder::BuilderException);
}

static void builder_kit_accepts_every_redirect_code()
{
	const char*	codes[] = { "301", "302" };

	for (std::size_t i = 0; i < 2; ++i) {
		std::string	src = std::string("server { listen 127.0.0.1:8080; route /old { redirect ")
			+ codes[i] + " /new; } }";
		Config	config = buildFrom(src);

		ASSERT_TRUE(config.getServers()[0].getRoutes()[0].getRedirect().has());
	}
}

static void builder_kit_rejects_body_size_non_numeric()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size big; }"),
		Builder::BuilderException);
}

// The byte count is a size_t: checking it through a long predicate would let
// everything past LONG_MAX wrap into the accepted range.
static void builder_kit_rejects_body_size_overflowing_size_t()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size 18446744073709551615; }"),
		Builder::BuilderException);
}

static void builder_kit_rejects_body_size_above_upper_bound()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size 4294967296; }"),
		Builder::BuilderException);
}

static void builder_kit_accepts_body_size_at_upper_bound()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size 2147483647; }");

	ASSERT_EQ(config.getServers()[0].getClientMaxBodySize(), (std::size_t)2147483647);
}

// A route may narrow (or widen) the server-wide cap; resolveMaxBodySize is the
// single place that knows the fallback rule.
static void builder_kit_route_overrides_body_size()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size 1000;"
		" route /small { client_max_body_size 100; }"
		" route /big { client_max_body_size 2000; }"
		" route /inherits { autoindex on; } }");
	const ServerConfig& server = config.getServers()[0];

	ASSERT_EQ(server.resolveMaxBodySize("/small"), (std::size_t)100);
	ASSERT_EQ(server.resolveMaxBodySize("/big"), (std::size_t)2000);
	ASSERT_EQ(server.resolveMaxBodySize("/inherits"), (std::size_t)1000);
}

// No route matches at all -> the server-wide value still applies.
static void builder_kit_body_size_falls_back_without_route()
{
	Config config = buildFrom(
		"server { listen 127.0.0.1:8080; client_max_body_size 1000; }");

	ASSERT_EQ(config.getServers()[0].resolveMaxBodySize("/anything"), (std::size_t)1000);
}

static void builder_kit_rejects_route_body_size_non_numeric()
{
	ASSERT_THROW(buildFrom(
		"server { listen 127.0.0.1:8080; route / { client_max_body_size big; } }"),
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
	RUN(builder_kit_rejects_upload_enable_without_store);
	RUN(builder_kit_accepts_upload_enable_with_store_in_any_order);
	RUN(builder_kit_rejects_empty_upload_store);
	RUN(builder_kit_rejects_empty_route_path);
	RUN(builder_kit_rejects_route_path_without_leading_slash);
	RUN(builder_kit_accepts_absolute_route_path);
	RUN(builder_kit_rejects_duplicate_route_path);
	RUN(builder_kit_accepts_same_route_path_in_another_server);
	RUN(builder_kit_rejects_empty_alias);
	RUN(builder_kit_rejects_empty_index);
	RUN(builder_kit_accepts_route_without_alias_or_index);
	RUN(builder_kit_rejects_unknown_method);
	RUN(builder_kit_rejects_cgi_extension_without_dot);
	RUN(builder_kit_rejects_status_out_of_range);
	RUN(builder_kit_rejects_status_non_numeric);
	RUN(builder_kit_rejects_redirect_invalid_status);
	RUN(builder_kit_rejects_redirect_non_3xx_status);
	RUN(builder_kit_rejects_redirect_unsupported_3xx_status);
	RUN(builder_kit_accepts_every_redirect_code);
	RUN(builder_kit_route_overrides_body_size);
	RUN(builder_kit_body_size_falls_back_without_route);
	RUN(builder_kit_rejects_route_body_size_non_numeric);
	RUN(builder_kit_rejects_body_size_non_numeric);
	RUN(builder_kit_rejects_body_size_overflowing_size_t);
	RUN(builder_kit_rejects_body_size_above_upper_bound);
	RUN(builder_kit_accepts_body_size_at_upper_bound);

	// end to end
	RUN(config_kit_builds_from_default_conf);
	RUN(config_kit_rejects_missing_file);

	return test_summary();
}
