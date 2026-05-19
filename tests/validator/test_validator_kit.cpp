#include "../test_runner.hpp"
#include "validator_test_kit.hpp"

// ============================================================================
// HAPPY PATH
// ============================================================================

static void validator_kit_accepts_minimal_server()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_multiple_servers()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"}\n"
		"server {\n"
		"listen 9090;\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_server_with_route()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /api {\n"
		"allow_methods GET POST DELETE;\n"
		"index index.html;\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_error_block_with_status()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error {\n"
		"status 404 /errors/404.html;\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_full_realistic_config()
{
	ValidatorTestKit kit;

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
		"allow_methods GET;\n"
		"}\n"
		"route /upload {\n"
		"upload_enable on;\n"
		"upload_store /var/uploads;\n"
		"allow_methods POST;\n"
		"}\n"
		"route /old {\n"
		"redirect 301 /new;\n"
		"}\n"
		"route /scripts {\n"
		"cgi_pass .php /usr/bin/php-cgi;\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_autoindex_on_and_off()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { autoindex on; }\n"
		"route /b { autoindex off; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

static void validator_kit_accepts_all_allowed_methods()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { allow_methods GET POST DELETE TRACE; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectValid());
}

// ============================================================================
// SAD PATH — required children
// ============================================================================

static void validator_kit_rejects_server_without_listen()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"route /api { allow_methods GET; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("required"));
}

static void validator_kit_rejects_error_block_without_status()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error {\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("required"));
}

// ============================================================================
// SAD PATH — disallowed children
// ============================================================================

static void validator_kit_rejects_server_inside_server()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"server {\n"
		"listen 9090;\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("not allowed"));
}

static void validator_kit_rejects_route_inside_route()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /outer {\n"
		"route /inner { allow_methods GET; }\n"
		"}\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("not allowed"));
}

static void validator_kit_rejects_listen_inside_route()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /api { listen 9090; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("not allowed"));
}

// ============================================================================
// SAD PATH — OnOffPolicy
// ============================================================================

static void validator_kit_rejects_autoindex_invalid_value()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { autoindex yes; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("'on' or 'off'"));
}

static void validator_kit_rejects_upload_enable_no_args()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { upload_enable; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("exactly one"));
}

// ============================================================================
// SAD PATH — AllowMethodsPolicy
// ============================================================================

static void validator_kit_rejects_allow_methods_empty()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { allow_methods; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("at least one"));
}

static void validator_kit_rejects_allow_methods_unknown_verb()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { allow_methods GET PUT; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("GET, POST, DELETE or TRACE"));
}

// ============================================================================
// SAD PATH — CgiPassPolicy
// ============================================================================

static void validator_kit_rejects_cgi_pass_wrong_arg_count()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { cgi_pass /usr/bin/php-cgi; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("extension and interpreter"));
}

static void validator_kit_rejects_cgi_pass_extension_without_dot()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /a { cgi_pass php /usr/bin/php-cgi; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("must start with '.'"));
}

// ============================================================================
// SAD PATH — StatusUrlPolicy
// ============================================================================

static void validator_kit_rejects_status_too_few_args()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error { status 404; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("at least one status code"));
}

static void validator_kit_rejects_status_invalid_code()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error { status 200 /ok.html; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("300-599"));
}

static void validator_kit_rejects_status_non_numeric_code()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"error { status abc /err.html; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("valid status code"));
}

static void validator_kit_rejects_redirect_invalid_status()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"
		"listen 8080;\n"
		"route /old { redirect 200 /new; }\n"
		"}\n"
	);

	ASSERT_TRUE(kit.expectInvalidWith("300-599"));
}

// ============================================================================
// SAD PATH — line numbers
// ============================================================================

static void validator_kit_reports_error_at_offending_line()
{
	ValidatorTestKit kit;

	kit.source(
		"server {\n"        // line 1
		"listen 8080;\n"    // line 2
		"route /a {\n"      // line 3
		"autoindex maybe;\n"// line 4 — offending
		"}\n"               // line 5
		"}\n"               // line 6
	);

	ASSERT_TRUE(kit.expectInvalidAtLine(4));
}

// ---- main ------------------------------------------------------------------

int main()
{
	std::cout << "=== Validator Test Kit ===\n";

	// happy: structural
	RUN(validator_kit_accepts_minimal_server);
	RUN(validator_kit_accepts_multiple_servers);
	RUN(validator_kit_accepts_server_with_route);
	RUN(validator_kit_accepts_error_block_with_status);
	RUN(validator_kit_accepts_full_realistic_config);
	RUN(validator_kit_accepts_autoindex_on_and_off);
	RUN(validator_kit_accepts_all_allowed_methods);

	// sad: required children
	RUN(validator_kit_rejects_server_without_listen);
	RUN(validator_kit_rejects_error_block_without_status);

	// sad: disallowed children
	RUN(validator_kit_rejects_server_inside_server);
	RUN(validator_kit_rejects_route_inside_route);
	RUN(validator_kit_rejects_listen_inside_route);

	// sad: OnOffPolicy
	RUN(validator_kit_rejects_autoindex_invalid_value);
	RUN(validator_kit_rejects_upload_enable_no_args);

	// sad: AllowMethodsPolicy
	RUN(validator_kit_rejects_allow_methods_empty);
	RUN(validator_kit_rejects_allow_methods_unknown_verb);

	// sad: CgiPassPolicy
	RUN(validator_kit_rejects_cgi_pass_wrong_arg_count);
	RUN(validator_kit_rejects_cgi_pass_extension_without_dot);

	// sad: StatusUrlPolicy
	RUN(validator_kit_rejects_status_too_few_args);
	RUN(validator_kit_rejects_status_invalid_code);
	RUN(validator_kit_rejects_status_non_numeric_code);
	RUN(validator_kit_rejects_redirect_invalid_status);

	// sad: line numbers
	RUN(validator_kit_reports_error_at_offending_line);

	return test_summary();
}
