#include "test_runner.hpp"
#include "../confParser/ConfigParser.hpp"
#include "../confParser/ConfigError.hpp"
#include <sstream>

// ============================================================================
// HAPPY PATH
// ============================================================================

// ---- constructor -----------------------------------------------------------

static void file_not_found_throws()
{
	ASSERT_THROW(ConfigParser p("/nonexistent/does_not_exist.conf"), ConfigError);
}

static void stream_constructor_no_throw()
{
	std::istringstream ss("");
	ASSERT_NO_THROW(ConfigParser p(ss));
}

// ---- empty / trivial -------------------------------------------------------

static void empty_returns_empty()
{
	std::istringstream ss("");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse().size(), (std::size_t)0);
}

static void comment_only_returns_empty()
{
	std::istringstream ss("# comment\n# another\n");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse().size(), (std::size_t)0);
}

static void single_empty_server()
{
	std::istringstream ss("server { }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse().size(), (std::size_t)1);
}

// ---- listen ----------------------------------------------------------------

static void listen_single()
{
	std::istringstream ss("server { listen 127.0.0.1:8080; }");
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs[0].listen.size(), (std::size_t)1);
	ASSERT_EQ(cfgs[0].listen[0], std::string("127.0.0.1:8080"));
}

static void listen_multiple_accumulate()
{
	std::istringstream ss("server { listen 127.0.0.1:8080; listen 0.0.0.0:80; }");
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs[0].listen.size(), (std::size_t)2);
	ASSERT_EQ(cfgs[0].listen[0], std::string("127.0.0.1:8080"));
	ASSERT_EQ(cfgs[0].listen[1], std::string("0.0.0.0:80"));
}

// ---- server_name -----------------------------------------------------------

static void server_name_single()
{
	std::istringstream ss("server { server_name example; }");
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs[0].server_name.size(), (std::size_t)1);
	ASSERT_EQ(cfgs[0].server_name[0], std::string("example"));
}

// ---- client_max_body_size --------------------------------------------------

static void client_max_body_size_at_server()
{
	std::istringstream ss("server { client_max_body_size 2M; }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse()[0].client_max_body_size, std::string("2M"));
}

// ---- error_page (server level) ---------------------------------------------

static void error_page_single_code_server()
{
	std::istringstream ss("server { error_page 404 /errors/404.html; }");
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs[0].error_pages.count(404), (std::size_t)1);
	ASSERT_EQ(cfgs[0].error_pages[404], std::string("/errors/404.html"));
}

static void error_page_multiple_codes_server()
{
	std::istringstream ss("server { error_page 500 502 503 504 /errors/50x.html; }");
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs[0].error_pages.count(500), (std::size_t)1);
	ASSERT_EQ(cfgs[0].error_pages.count(504), (std::size_t)1);
}

// ---- route block → LocationConfig ------------------------------------------

static void route_creates_location()
{
	std::istringstream ss("server { route / { } }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse()[0].locations.size(), (std::size_t)1);
}

static void route_path_captured()
{
	std::istringstream ss("server { route /test { } }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse()[0].locations[0].path, std::string("/test"));
}

// ---- route directives (webserv.conf) ---------------------------------------

static void route_allow_methods()
{
	std::istringstream ss("server { route /test { allow_methods GET POST DELETE TRACE; } }");
	ConfigParser p(ss);
	LocationConfig loc = p.parse()[0].locations[0];
	ASSERT_EQ(loc.allowed_methods.size(), (std::size_t)4);
	ASSERT_EQ(loc.allowed_methods[0], std::string("GET"));
	ASSERT_EQ(loc.allowed_methods[1], std::string("POST"));
	ASSERT_EQ(loc.allowed_methods[2], std::string("DELETE"));
	ASSERT_EQ(loc.allowed_methods[3], std::string("TRACE"));
}

static void route_alias()
{
	std::istringstream ss("server { route /test { alias /kiosk; } }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse()[0].locations[0].alias, std::string("/kiosk"));
}

static void route_autoindex_on()
{
	std::istringstream ss("server { route /test { autoindex on; } }");
	ConfigParser p(ss);
	ASSERT_TRUE(p.parse()[0].locations[0].autoindex);
}

static void route_autoindex_off()
{
	std::istringstream ss("server { route /test { autoindex off; } }");
	ConfigParser p(ss);
	ASSERT_FALSE(p.parse()[0].locations[0].autoindex);
}

static void route_error_page()
{
	std::istringstream ss("server { route /test { error_page 404 /errors/404.html; } }");
	ConfigParser p(ss);
	LocationConfig loc = p.parse()[0].locations[0];
	ASSERT_EQ(loc.error_pages.count(404), (std::size_t)1);
	ASSERT_EQ(loc.error_pages[404], std::string("/errors/404.html"));
}

static void route_index()
{
	std::istringstream ss("server { route /test { index index.html; } }");
	ConfigParser p(ss);
	ASSERT_EQ(p.parse()[0].locations[0].index, std::string("index.html"));
}

static void route_upload_enable_and_store()
{
	std::istringstream ss("server { route /test { upload_enable on; upload_store /www/data/uploads; } }");
	ConfigParser p(ss);
	LocationConfig loc = p.parse()[0].locations[0];
	ASSERT_TRUE(loc.upload_enable);
	ASSERT_EQ(loc.upload_path, std::string("/www/data/uploads"));
}

static void route_redirect()
{
	std::istringstream ss("server { route /test { redirect 301 \"http://www.w3.org/hypertext/WWW/NewLocation.html\"; } }");
	ConfigParser p(ss);
	LocationConfig loc = p.parse()[0].locations[0];
	ASSERT_EQ(loc.redirect_code, 301);
	ASSERT_EQ(loc.redirect_target, std::string("http://www.w3.org/hypertext/WWW/NewLocation.html"));
}

static void route_cgi_pass()
{
	std::istringstream ss("server { route /test { cgi_pass .py /usr/bin/python3; } }");
	ConfigParser p(ss);
	LocationConfig loc = p.parse()[0].locations[0];
	ASSERT_EQ(loc.cgi_pass.count(std::string(".py")), (std::size_t)1);
	ASSERT_EQ(loc.cgi_pass[std::string(".py")], std::string("/usr/bin/python3"));
}

// ---- full webserv.conf integration -----------------------------------------

static void full_webserv_conf_fragment()
{
	std::istringstream ss(
		"server {\n"
		"    listen 127.0.0.1:8080;\n"
		"    listen 0.0.0.0:80;\n"
		"    server_name example;\n"
		"    client_max_body_size 2M;\n"
		"    route /test {\n"
		"        allow_methods GET POST DELETE TRACE;\n"
		"        alias /kiosk;\n"
		"        autoindex on;\n"
		"        error_page 404 /errors/404.html;\n"
		"        index index.html;\n"
		"        upload_enable on;\n"
		"        upload_store /www/data/uploads;\n"
		"        redirect 301 \"http://www.w3.org/hypertext/WWW/NewLocation.html\";\n"
		"        cgi_pass .py /usr/bin/python3;\n"
		"    }\n"
		"}"
	);
	ConfigParser p(ss);
	std::vector<ServerConfig> cfgs = p.parse();

	ASSERT_EQ(cfgs.size(), (std::size_t)1);

	const ServerConfig& srv = cfgs[0];
	ASSERT_EQ(srv.listen.size(), (std::size_t)2);
	ASSERT_EQ(srv.server_name.size(), (std::size_t)1);
	ASSERT_EQ(srv.server_name[0], std::string("example"));
	ASSERT_EQ(srv.client_max_body_size, std::string("2M"));
	ASSERT_EQ(srv.locations.size(), (std::size_t)1);

	const LocationConfig& loc = srv.locations[0];
	ASSERT_EQ(loc.path, std::string("/test"));
	ASSERT_EQ(loc.allowed_methods.size(), (std::size_t)4);
	ASSERT_EQ(loc.alias, std::string("/kiosk"));
	ASSERT_TRUE(loc.autoindex);
	ASSERT_EQ(loc.error_pages.count(404), (std::size_t)1);
	ASSERT_EQ(loc.index, std::string("index.html"));
	ASSERT_TRUE(loc.upload_enable);
	ASSERT_EQ(loc.upload_path, std::string("/www/data/uploads"));
	ASSERT_EQ(loc.redirect_code, 301);
	ASSERT_EQ(loc.cgi_pass.count(std::string(".py")), (std::size_t)1);
}

// ---- integration with actual file ------------------------------------------

static void webserv_conf_file_parses()
{
	ConfigParser p("../config/webserv.conf");
	std::vector<ServerConfig> cfgs = p.parse();
	ASSERT_EQ(cfgs.size(), (std::size_t)1);
	ASSERT_EQ(cfgs[0].listen.size(), (std::size_t)2);
	ASSERT_EQ(cfgs[0].locations.size(), (std::size_t)1);
}

// ============================================================================
// SAD PATH
// ============================================================================

static void missing_semicolon_throws_parse_error()
{
	std::istringstream ss("server { listen 80 }");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unclosed_server_throws_parse_error()
{
	std::istringstream ss("server {");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unknown_server_directive_throws_semantic_error()
{
	std::istringstream ss("server { unknown_directive value; }");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), SemanticError);
}

static void unknown_route_directive_throws_semantic_error()
{
	std::istringstream ss("server { route / { bogus_thing value; } }");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), SemanticError);
}

static void top_level_non_server_throws_semantic_error()
{
	std::istringstream ss("listen 8080;");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), SemanticError);
}

static void route_without_path_throws_semantic_error()
{
	std::istringstream ss("server { route { } }");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), SemanticError);
}

static void redirect_non_numeric_code_throws_semantic_error()
{
	std::istringstream ss("server { route / { redirect notacode /target; } }");
	ConfigParser p(ss);
	ASSERT_THROW(p.parse(), SemanticError);
}

// ---- main ------------------------------------------------------------------

int main()
{
	std::cout << "=== ConfigParser ===\n";

	// happy: constructor
	RUN(file_not_found_throws);
	RUN(stream_constructor_no_throw);

	// happy: empty / trivial
	RUN(empty_returns_empty);
	RUN(comment_only_returns_empty);
	RUN(single_empty_server);

	// happy: listen
	RUN(listen_single);
	RUN(listen_multiple_accumulate);

	// happy: server_name
	RUN(server_name_single);

	// happy: client_max_body_size
	RUN(client_max_body_size_at_server);

	// happy: error_page (server)
	RUN(error_page_single_code_server);
	RUN(error_page_multiple_codes_server);

	// happy: route block
	RUN(route_creates_location);
	RUN(route_path_captured);

	// happy: route directives
	RUN(route_allow_methods);
	RUN(route_alias);
	RUN(route_autoindex_on);
	RUN(route_autoindex_off);
	RUN(route_error_page);
	RUN(route_index);
	RUN(route_upload_enable_and_store);
	RUN(route_redirect);
	RUN(route_cgi_pass);

	// happy: full integration
	RUN(full_webserv_conf_fragment);
	RUN(webserv_conf_file_parses);

	// sad path
	RUN(missing_semicolon_throws_parse_error);
	RUN(unclosed_server_throws_parse_error);
	RUN(unknown_server_directive_throws_semantic_error);
	RUN(unknown_route_directive_throws_semantic_error);
	RUN(top_level_non_server_throws_semantic_error);
	RUN(route_without_path_throws_semantic_error);
	RUN(redirect_non_numeric_code_throws_semantic_error);

	return test_summary();
}
