#include "test_runner.hpp"
#include "../confParser/Tokenizer.hpp"
#include "../confParser/ConfigError.hpp"
#include <sstream>

// ============================================================================
// HAPPY PATH
// ============================================================================

// ---- empty / whitespace ----------------------------------------------------

static void empty_stream_is_empty()
{
	std::istringstream ss("");
	Tokenizer t(ss);
	ASSERT_TRUE(t.empty());
}

static void empty_stream_peek_is_eof()
{
	std::istringstream ss("");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek().getType(), EOF_TOKEN);
}

static void empty_stream_next_is_eof()
{
	std::istringstream ss("");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), EOF_TOKEN);
}

static void whitespace_only_gives_eof()
{
	std::istringstream ss("   \t  \t  ");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek().getType(), EOF_TOKEN);
}

static void blank_lines_skipped()
{
	std::istringstream ss("\n\n\n");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek().getType(), EOF_TOKEN);
}

// ---- comments --------------------------------------------------------------

static void comment_only_line_gives_eof()
{
	std::istringstream ss("# this is a comment");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek().getType(), EOF_TOKEN);
}

static void inline_comment_stops_at_hash()
{
	std::istringstream ss("listen 8080; # default port");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), WORD);      // listen
	ASSERT_EQ(t.next().getType(), WORD);      // 8080
	ASSERT_EQ(t.next().getType(), SEMICOLON); // ;
	ASSERT_EQ(t.next().getType(), EOF_TOKEN);
}

static void multiline_comments_skipped()
{
	std::istringstream ss("# comment 1\n# comment 2\nserver");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
}

// ---- WORD tokens -----------------------------------------------------------

static void single_word()
{
	std::istringstream ss("server");
	Tokenizer t(ss);
	Token tok = t.next();
	ASSERT_EQ(tok.getType(), WORD);
	ASSERT_EQ(tok.getValue(), std::string("server"));
}

static void word_with_dots_and_colons()
{
	std::istringstream ss("127.0.0.1:8080");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("127.0.0.1:8080"));
}

static void word_with_slash()
{
	std::istringstream ss("/test");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("/test"));
}

static void word_with_dot_prefix()
{
	std::istringstream ss(".py");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string(".py"));
}

static void word_size_suffix()
{
	std::istringstream ss("2M");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("2M"));
}

// ---- specials --------------------------------------------------------------

static void lbrace_type()
{
	std::istringstream ss("{");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), L_BRACE);
}

static void rbrace_type()
{
	std::istringstream ss("}");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), R_BRACE);
}

static void semicolon_type()
{
	std::istringstream ss(";");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

static void specials_adjacent_to_words()
{
	std::istringstream ss("server{");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
	ASSERT_EQ(t.next().getType(), L_BRACE);
}

static void semicolon_glued_to_word()
{
	std::istringstream ss("8080;");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("8080"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

// ---- quoted words ----------------------------------------------------------

static void quoted_word_is_word_type()
{
	std::istringstream ss("\"hello world\"");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getType(), WORD);
}

static void quoted_word_strips_quotes()
{
	std::istringstream ss("\"hello world\"");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("hello world"));
}

static void quoted_word_preserves_specials()
{
	std::istringstream ss("\"a;b{c}\"");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("a;b{c}"));
}

static void quoted_url_from_webserv_conf()
{
	std::istringstream ss("redirect 301 \"http://www.w3.org/hypertext/WWW/NewLocation.html\";");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("redirect"));
	ASSERT_EQ(t.next().getValue(), std::string("301"));
	ASSERT_EQ(t.next().getValue(), std::string("http://www.w3.org/hypertext/WWW/NewLocation.html"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

// ---- whitespace handling ---------------------------------------------------

static void leading_whitespace_skipped()
{
	std::istringstream ss("   server");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
}

static void tab_indentation_skipped()
{
	std::istringstream ss("\t\tlisten 8080;");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("listen"));
}

static void mixed_whitespace()
{
	std::istringstream ss("  \t  server  \t  {");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
	ASSERT_EQ(t.next().getType(), L_BRACE);
}

// ---- multi-token sequences (webserv.conf lines) ----------------------------

static void server_block_open()
{
	std::istringstream ss("server {");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
	ASSERT_EQ(t.next().getType(), L_BRACE);
	ASSERT_EQ(t.next().getType(), EOF_TOKEN);
}

static void listen_directive()
{
	std::istringstream ss("    listen 127.0.0.1:8080;");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("listen"));
	ASSERT_EQ(t.next().getValue(), std::string("127.0.0.1:8080"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

static void route_block_open()
{
	std::istringstream ss("    route /test {");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("route"));
	ASSERT_EQ(t.next().getValue(), std::string("/test"));
	ASSERT_EQ(t.next().getType(), L_BRACE);
}

static void allow_methods_multiple_args()
{
	std::istringstream ss("        allow_methods GET POST DELETE TRACE;");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("allow_methods"));
	ASSERT_EQ(t.next().getValue(), std::string("GET"));
	ASSERT_EQ(t.next().getValue(), std::string("POST"));
	ASSERT_EQ(t.next().getValue(), std::string("DELETE"));
	ASSERT_EQ(t.next().getValue(), std::string("TRACE"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

static void cgi_pass_directive()
{
	std::istringstream ss("        cgi_pass .py /usr/bin/python3;");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("cgi_pass"));
	ASSERT_EQ(t.next().getValue(), std::string(".py"));
	ASSERT_EQ(t.next().getValue(), std::string("/usr/bin/python3"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
}

// ---- multi-line (full config fragment) -------------------------------------

static void tokens_across_lines()
{
	std::istringstream ss("server {\n    listen 8080;\n}");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
	ASSERT_EQ(t.next().getType(), L_BRACE);
	ASSERT_EQ(t.next().getValue(), std::string("listen"));
	ASSERT_EQ(t.next().getValue(), std::string("8080"));
	ASSERT_EQ(t.next().getType(), SEMICOLON);
	ASSERT_EQ(t.next().getType(), R_BRACE);
	ASSERT_EQ(t.next().getType(), EOF_TOKEN);
}

// ---- source location -------------------------------------------------------

static void first_token_line_1()
{
	std::istringstream ss("server");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getLine(), (std::size_t)1);
}

static void second_line_token()
{
	std::istringstream ss("\nserver");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getLine(), (std::size_t)2);
}

static void column_1_based()
{
	std::istringstream ss("server");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getColumn(), (std::size_t)1);
}

static void column_after_spaces()
{
	std::istringstream ss("    listen");
	Tokenizer t(ss);
	ASSERT_EQ(t.next().getColumn(), (std::size_t)5);
}

// ---- peek / lookahead ------------------------------------------------------

static void peek_does_not_consume()
{
	std::istringstream ss("server {");
	Tokenizer t(ss);
	std::string v1 = t.peek().getValue();
	std::string v2 = t.peek().getValue();
	ASSERT_EQ(v1, v2);
	ASSERT_EQ(t.next().getValue(), std::string("server"));
}

static void peek_2_is_second_token()
{
	std::istringstream ss("listen 8080;");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek(2).getValue(), std::string("8080"));
}

static void peek_beyond_eof_returns_eof()
{
	std::istringstream ss("a");
	Tokenizer t(ss);
	ASSERT_EQ(t.peek(5).getType(), EOF_TOKEN);
}

static void not_empty_before_consume()
{
	std::istringstream ss("word");
	Tokenizer t(ss);
	ASSERT_FALSE(t.empty());
}

static void empty_after_all_consumed()
{
	std::istringstream ss("a");
	Tokenizer t(ss);
	t.next();           // "a"
	t.next();           // EOF_TOKEN consumed
	ASSERT_TRUE(t.empty());
}

// ============================================================================
// SAD PATH
// ============================================================================

static void unterminated_quote_throws()
{
	std::istringstream ss("\"unterminated");
	Tokenizer t(ss);
	ASSERT_THROW(t.next(), LexError);
}

static void unterminated_quote_midline_throws()
{
	std::istringstream ss("redirect 301 \"http://example.com");
	Tokenizer t(ss);
	t.next(); // redirect
	t.next(); // 301
	ASSERT_THROW(t.next(), LexError);
}

// ---- main ------------------------------------------------------------------

int main()
{
	std::cout << "=== Tokenizer ===\n";

	// happy: empty / whitespace
	RUN(empty_stream_is_empty);
	RUN(empty_stream_peek_is_eof);
	RUN(empty_stream_next_is_eof);
	RUN(whitespace_only_gives_eof);
	RUN(blank_lines_skipped);

	// happy: comments
	RUN(comment_only_line_gives_eof);
	RUN(inline_comment_stops_at_hash);
	RUN(multiline_comments_skipped);

	// happy: words
	RUN(single_word);
	RUN(word_with_dots_and_colons);
	RUN(word_with_slash);
	RUN(word_with_dot_prefix);
	RUN(word_size_suffix);

	// happy: specials
	RUN(lbrace_type);
	RUN(rbrace_type);
	RUN(semicolon_type);
	RUN(specials_adjacent_to_words);
	RUN(semicolon_glued_to_word);

	// happy: quoted words
	RUN(quoted_word_is_word_type);
	RUN(quoted_word_strips_quotes);
	RUN(quoted_word_preserves_specials);
	RUN(quoted_url_from_webserv_conf);

	// happy: whitespace
	RUN(leading_whitespace_skipped);
	RUN(tab_indentation_skipped);
	RUN(mixed_whitespace);

	// happy: multi-token (webserv.conf lines)
	RUN(server_block_open);
	RUN(listen_directive);
	RUN(route_block_open);
	RUN(allow_methods_multiple_args);
	RUN(cgi_pass_directive);

	// happy: multi-line
	RUN(tokens_across_lines);

	// happy: source location
	RUN(first_token_line_1);
	RUN(second_line_token);
	RUN(column_1_based);
	RUN(column_after_spaces);

	// happy: peek / lookahead
	RUN(peek_does_not_consume);
	RUN(peek_2_is_second_token);
	RUN(peek_beyond_eof_returns_eof);
	RUN(not_empty_before_consume);
	RUN(empty_after_all_consumed);

	// sad path
	RUN(unterminated_quote_throws);
	RUN(unterminated_quote_midline_throws);

	return test_summary();
}
