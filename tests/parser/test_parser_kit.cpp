#include "../test_runner.hpp"
#include "parser_test_kit.hpp"

static void parser_kit_matches_nested_server_tree()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error {\n"
		"status 404 /errors/404.html;\n"
		"}\n"
		"route /api {\n"
		"allow_methods GET POST;\n"
		"index index.html;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(error()
				.child(status().arg("404").arg("/errors/404.html")))
			.child(route().arg("/api")
				.child(allowMethods().arg("GET").arg("POST"))
				.child(indexDirective().arg("index.html"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_reports_unknown_directive()
{
	ParserTestKit kit;

	kit.source("server { not_a_directive; }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_quoted_directive_name()
{
	ParserTestKit kit;

	kit.source("\"server\" { listen 8080; }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_quoted_nested_directive_name()
{
	ParserTestKit kit;

	kit.source("server { \"listen\" 8080; }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_parses_multiple_servers()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"}\n"
		"server {\n"
		"listen 9090;\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server().child(listen().arg("8080")))
		.child(server().child(listen().arg("9090")));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_parses_all_simple_directives_in_route()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"client_max_body_size 1048576;\n"
		"route /files {\n"
		"alias /var/www/files;\n"
		"autoindex on;\n"
		"index index.html;\n"
		"allow_methods GET POST DELETE;\n"
		"upload_enable on;\n"
		"upload_store /tmp/uploads;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(clientMaxBodySize().arg("1048576"))
			.child(route().arg("/files")
				.child(alias().arg("/var/www/files"))
				.child(autoindex().arg("on"))
				.child(indexDirective().arg("index.html"))
				.child(allowMethods().arg("GET").arg("POST").arg("DELETE"))
				.child(uploadEnable().arg("on"))
				.child(uploadStore().arg("/tmp/uploads"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_accepts_quoted_string_arguments()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route \"/path with spaces\" {\n"
		"alias '/var/www/data';\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(route().arg("/path with spaces")
				.child(alias().arg("/var/www/data"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_handles_indented_lines()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"\tlisten 8080;\n"
		"    route /api {\n"
		"\t\tallow_methods GET;\n"
		"    }\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(route().arg("/api")
				.child(allowMethods().arg("GET"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_ignores_comments()
{
	ParserTestKit kit;

	kit.source(
		"# top-level comment\n"
		"server {\n"
		"# nested comment\n"
		"listen 8080; # trailing comment\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server().child(listen().arg("8080")));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_parses_status_with_many_codes()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error {\n"
		"status 500 502 503 504 /errors/5xx.html;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(error()
				.child(status()
					.arg("500").arg("502").arg("503").arg("504")
					.arg("/errors/5xx.html"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_parses_redirect_and_cgi_pass()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /old {\n"
		"redirect 301 /new;\n"
		"}\n"
		"route /scripts {\n"
		"cgi_pass .php /usr/bin/php-cgi;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(route().arg("/old")
				.child(redirect().arg("301").arg("/new")))
			.child(route().arg("/scripts")
				.child(cgiPass().arg(".php").arg("/usr/bin/php-cgi"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_parses_multiple_error_status_entries()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error {\n"
		"status 404 /errors/404.html;\n"
		"status 500 /errors/500.html;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(error()
				.child(status().arg("404").arg("/errors/404.html"))
				.child(status().arg("500").arg("/errors/500.html"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_handles_tightly_packed_tokens()
{
	ParserTestKit kit;

	kit.source("server{listen 8080;route /api{allow_methods GET;}}");

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(route().arg("/api")
				.child(allowMethods().arg("GET"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_parses_full_realistic_config()
{
	ParserTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"client_max_body_size 2097152;\n"
		"error {\n"
		"status 404 /errors/404.html;\n"
		"status 500 502 503 /errors/5xx.html;\n"
		"}\n"
		"route / {\n"
		"alias /var/www/html;\n"
		"autoindex off;\n"
		"index index.html;\n"
		"allow_methods GET HEAD;\n"
		"}\n"
		"route /upload {\n"
		"upload_enable on;\n"
		"upload_store /var/uploads;\n"
		"allow_methods POST;\n"
		"}\n"
		"}\n"
	);

	ExpectedNode expected = root()
		.child(server()
			.child(listen().arg("8080"))
			.child(clientMaxBodySize().arg("2097152"))
			.child(error()
				.child(status().arg("404").arg("/errors/404.html"))
				.child(status().arg("500").arg("502").arg("503").arg("/errors/5xx.html")))
			.child(route().arg("/")
				.child(alias().arg("/var/www/html"))
				.child(autoindex().arg("off"))
				.child(indexDirective().arg("index.html"))
				.child(allowMethods().arg("GET").arg("HEAD")))
			.child(route().arg("/upload")
				.child(uploadEnable().arg("on"))
				.child(uploadStore().arg("/var/uploads"))
				.child(allowMethods().arg("POST"))));

	ASSERT_TRUE(kit.expectTree(expected));
}

static void parser_kit_preserves_line_numbers()
{
	ParserTestKit kit;

	kit.source(
		"\n"
		"\n"
		"\n"
		"\n"
		"\n"
		"\n"
		"server {\n"
		"listen 8080;\n"
		"}\n"
	);

	Directive* root = kit.parse();
	const Directive* serverNode = root->getChildren()[0];
	const Directive* listenNode = serverNode->getChildren()[0];

	ASSERT_EQ(serverNode->getLine(), (std::size_t)7);
	ASSERT_EQ(listenNode->getLine(), (std::size_t)8);
}

// ============================================================================
// STRUCTURAL RULES (schema-driven, enforced at parse time)
// ============================================================================

static void parser_kit_rejects_empty_config()
{
	ParserTestKit kit;

	kit.source("");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_server_without_listen()
{
	ParserTestKit kit;

	kit.source("server { route /api { allow_methods GET; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_error_block_without_status()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; error { } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_server_inside_server()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; server { listen 9090; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_route_inside_route()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { route /b { } } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_listen_inside_route()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { listen 9090; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_top_level_route()
{
	ParserTestKit kit;

	kit.source("route /a { allow_methods GET; }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_listen_extra_args()
{
	ParserTestKit kit;

	kit.source("server { listen 8080 9090; }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

// RouteConfig carries a single index file, so the schema takes exactly one
// argument rather than silently dropping the extra ones.
static void parser_kit_rejects_index_extra_args()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { index index.html index.htm; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_index_without_args()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { index; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_upload_enable_without_args()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { upload_enable; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_allow_methods_empty()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route /a { allow_methods; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

static void parser_kit_rejects_route_without_path()
{
	ParserTestKit kit;

	kit.source("server { listen 8080; route { allow_methods GET; } }");

	ASSERT_THROW(kit.parse(), Parser::ParserException);
}

int main()
{
	std::cout << "=== Parser Test Kit ===\n";
	RUN(parser_kit_matches_nested_server_tree);
	RUN(parser_kit_reports_unknown_directive);
	RUN(parser_kit_rejects_quoted_directive_name);
	RUN(parser_kit_rejects_quoted_nested_directive_name);
	RUN(parser_kit_preserves_line_numbers);
	RUN(parser_kit_parses_multiple_servers);
	RUN(parser_kit_parses_all_simple_directives_in_route);
	RUN(parser_kit_accepts_quoted_string_arguments);
	RUN(parser_kit_handles_indented_lines);
	RUN(parser_kit_ignores_comments);
	RUN(parser_kit_parses_status_with_many_codes);
	RUN(parser_kit_parses_redirect_and_cgi_pass);
	RUN(parser_kit_parses_multiple_error_status_entries);
	RUN(parser_kit_handles_tightly_packed_tokens);
	RUN(parser_kit_parses_full_realistic_config);

	// structural rules
	RUN(parser_kit_rejects_empty_config);
	RUN(parser_kit_rejects_server_without_listen);
	RUN(parser_kit_rejects_error_block_without_status);
	RUN(parser_kit_rejects_server_inside_server);
	RUN(parser_kit_rejects_route_inside_route);
	RUN(parser_kit_rejects_listen_inside_route);
	RUN(parser_kit_rejects_top_level_route);
	RUN(parser_kit_rejects_listen_extra_args);
	RUN(parser_kit_rejects_index_extra_args);
	RUN(parser_kit_rejects_index_without_args);
	RUN(parser_kit_rejects_upload_enable_without_args);
	RUN(parser_kit_rejects_allow_methods_empty);
	RUN(parser_kit_rejects_route_without_path);
	return test_summary();
}
