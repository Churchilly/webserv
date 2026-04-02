#include "test_runner.hpp"
#include "../confParser/Parser.hpp"
#include "../confParser/Tokenizer.hpp"
#include "../confParser/ConfigError.hpp"
#include <sstream>

// ============================================================================
// HAPPY PATH
// ============================================================================

// ---- empty / trivial -------------------------------------------------------

static void empty_input_gives_no_directives()
{
	std::istringstream ss("");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse().size(), (std::size_t)0);
}

static void comment_only_gives_no_directives()
{
	std::istringstream ss("# just a comment\n");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse().size(), (std::size_t)0);
}

// ---- simple directives -----------------------------------------------------

static void simple_directive_name()
{
	std::istringstream ss("listen 8080;");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs.size(), (std::size_t)1);
	ASSERT_EQ(dirs[0].name, std::string("listen"));
}

static void simple_directive_single_arg()
{
	std::istringstream ss("listen 127.0.0.1:8080;");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].args.size(), (std::size_t)1);
	ASSERT_EQ(dirs[0].args[0], std::string("127.0.0.1:8080"));
}

static void simple_directive_is_not_block()
{
	std::istringstream ss("listen 8080;");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_FALSE(p.parse()[0].isBlock());
}

static void multiple_args()
{
	std::istringstream ss("allow_methods GET POST DELETE TRACE;");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].args.size(), (std::size_t)4);
	ASSERT_EQ(dirs[0].args[0], std::string("GET"));
	ASSERT_EQ(dirs[0].args[3], std::string("TRACE"));
}

static void no_args_directive()
{
	std::istringstream ss("something;");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse()[0].args.size(), (std::size_t)0);
}

static void two_sequential_directives()
{
	std::istringstream ss("listen 8080;\nserver_name example;");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs.size(), (std::size_t)2);
	ASSERT_EQ(dirs[0].name, std::string("listen"));
	ASSERT_EQ(dirs[1].name, std::string("server_name"));
}

// ---- block directives ------------------------------------------------------

static void empty_server_block()
{
	std::istringstream ss("server { }");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs.size(), (std::size_t)1);
	ASSERT_TRUE(dirs[0].isBlock());
	ASSERT_EQ(dirs[0].children.size(), (std::size_t)0);
}

static void server_block_name()
{
	std::istringstream ss("server { }");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse()[0].name, std::string("server"));
}

static void route_block_with_path_arg()
{
	std::istringstream ss("route /test { }");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].name, std::string("route"));
	ASSERT_EQ(dirs[0].args.size(), (std::size_t)1);
	ASSERT_EQ(dirs[0].args[0], std::string("/test"));
	ASSERT_TRUE(dirs[0].isBlock());
}

static void block_with_children()
{
	std::istringstream ss("server { listen 8080; server_name example; }");
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].children.size(), (std::size_t)2);
	ASSERT_EQ(dirs[0].children[0].name, std::string("listen"));
	ASSERT_EQ(dirs[0].children[1].name, std::string("server_name"));
}

static void nested_route_in_server()
{
	std::istringstream ss(
		"server {\n"
		"    listen 8080;\n"
		"    route /test {\n"
		"        alias /kiosk;\n"
		"    }\n"
		"}"
	);
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].children.size(), (std::size_t)2);
	ASSERT_EQ(dirs[0].children[0].name, std::string("listen"));
	ASSERT_TRUE(dirs[0].children[1].isBlock());
	ASSERT_EQ(dirs[0].children[1].name, std::string("route"));
	ASSERT_EQ(dirs[0].children[1].children[0].name, std::string("alias"));
}

static void multiple_route_blocks()
{
	std::istringstream ss(
		"server {\n"
		"    route / { index index.html; }\n"
		"    route /api { allow_methods GET POST; }\n"
		"}"
	);
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();
	ASSERT_EQ(dirs[0].children.size(), (std::size_t)2);
	ASSERT_TRUE(dirs[0].children[0].isBlock());
	ASSERT_TRUE(dirs[0].children[1].isBlock());
	ASSERT_EQ(dirs[0].children[0].args[0], std::string("/"));
	ASSERT_EQ(dirs[0].children[1].args[0], std::string("/api"));
}

static void multiple_server_blocks()
{
	std::istringstream ss("server { } server { } server { }");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse().size(), (std::size_t)3);
}

// ---- full webserv.conf fragment --------------------------------------------

static void webserv_conf_fragment()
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
	Tokenizer tok(ss);
	Parser p(tok);
	std::vector<Directive> dirs = p.parse();

	// top level: 1 server block
	ASSERT_EQ(dirs.size(), (std::size_t)1);
	ASSERT_EQ(dirs[0].name, std::string("server"));

	const Directive& srv = dirs[0];
	// server has: 2x listen, server_name, client_max_body_size, 1x route block = 5 children
	ASSERT_EQ(srv.children.size(), (std::size_t)5);
	ASSERT_EQ(srv.children[0].name, std::string("listen"));
	ASSERT_EQ(srv.children[1].name, std::string("listen"));
	ASSERT_EQ(srv.children[2].name, std::string("server_name"));
	ASSERT_EQ(srv.children[3].name, std::string("client_max_body_size"));

	const Directive& route = srv.children[4];
	ASSERT_EQ(route.name, std::string("route"));
	ASSERT_EQ(route.args[0], std::string("/test"));
	// route has 9 child directives
	ASSERT_EQ(route.children.size(), (std::size_t)9);
	ASSERT_EQ(route.children[0].name, std::string("allow_methods"));
	ASSERT_EQ(route.children[7].name, std::string("redirect"));
	ASSERT_EQ(route.children[8].name, std::string("cgi_pass"));
}

// ---- source location -------------------------------------------------------

static void directive_has_line_info()
{
	std::istringstream ss("listen 80;");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse()[0].line, (std::size_t)1);
}

static void second_line_directive()
{
	std::istringstream ss("\nlisten 80;");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_EQ(p.parse()[0].line, (std::size_t)2);
}

// ============================================================================
// SAD PATH
// ============================================================================

static void missing_semicolon_throws()
{
	std::istringstream ss("listen 80");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unclosed_block_throws()
{
	std::istringstream ss("server {");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unexpected_rbrace_throws()
{
	std::istringstream ss("}");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unexpected_semicolon_at_top_level_throws()
{
	std::istringstream ss(";");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

static void unclosed_nested_block_throws()
{
	std::istringstream ss("server { route /test {");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

static void extra_rbrace_throws()
{
	std::istringstream ss("server { } }");
	Tokenizer tok(ss);
	Parser p(tok);
	ASSERT_THROW(p.parse(), ParseError);
}

// ---- main ------------------------------------------------------------------

int main()
{
	std::cout << "=== Parser ===\n";

	// happy: empty / trivial
	RUN(empty_input_gives_no_directives);
	RUN(comment_only_gives_no_directives);

	// happy: simple directives
	RUN(simple_directive_name);
	RUN(simple_directive_single_arg);
	RUN(simple_directive_is_not_block);
	RUN(multiple_args);
	RUN(no_args_directive);
	RUN(two_sequential_directives);

	// happy: block directives
	RUN(empty_server_block);
	RUN(server_block_name);
	RUN(route_block_with_path_arg);
	RUN(block_with_children);
	RUN(nested_route_in_server);
	RUN(multiple_route_blocks);
	RUN(multiple_server_blocks);

	// happy: full fragment
	RUN(webserv_conf_fragment);

	// happy: source location
	RUN(directive_has_line_info);
	RUN(second_line_directive);

	// sad path
	RUN(missing_semicolon_throws);
	RUN(unclosed_block_throws);
	RUN(unexpected_rbrace_throws);
	RUN(unexpected_semicolon_at_top_level_throws);
	RUN(unclosed_nested_block_throws);
	RUN(extra_rbrace_throws);

	return test_summary();
}
