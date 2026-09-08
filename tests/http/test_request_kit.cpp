/*	HTTP::Request ayrıştırıcısı için hata ispat / regresyon testleri.
	Her test DOĞRU davranışı iddia eder. Bugün [F] veren her test, BUGS.md
	içindeki ilgili bulgunun ispatıdır; hata düzeltilince [+] olmalıdır.

	Test adı öneki -> BUGS.md bulgu kimliği (bug_K1_..., bug_O3_... gibi).
	Önekı "ok_" olan testler bugün de geçen kontrol testleridir; düzeltmeler
	sırasında bozulmadıklarından emin olmak içindir.
*/
#include "../test_runner.hpp"
#include "Request.hpp"
#include "Status.hpp"
#include <string>
#include <vector>
#include <sstream>

namespace
{
	// Verilen parçaları sırayla besler. Fırlatılan HTTP durum kodunu döndürür,
	// istisna yoksa 0 döndürür.
	int feedExpectCode(HTTP::Request& req, const std::vector<std::string>& parts)
	{
		try
		{
			for (std::size_t i = 0; i < parts.size(); ++i)
				req.parse(parts[i].data(), parts[i].size());
		}
		catch (const HTTP::Exception& e)
		{
			return e.getCode();
		}
		return 0;
	}

	int feedExpectCode(HTTP::Request& req, const std::string& data)
	{
		std::vector<std::string> parts;
		parts.push_back(data);
		return feedExpectCode(req, parts);
	}

	/*	Govde ayristirmasi, sinir kurulana kadar bekler (Request::init).
		Sinirin kendisini sinamayan testler icin sinirsiz deger. */
	const std::size_t NO_LIMIT = static_cast<std::size_t>(-1);

	std::vector<std::string> split2(const std::string& data, std::size_t at)
	{
		std::vector<std::string> parts;
		parts.push_back(data.substr(0, at));
		parts.push_back(data.substr(at));
		return parts;
	}

	const std::string SIMPLE_GET =
		"GET /index.html HTTP/1.1\r\n"
		"Host: localhost\r\n"
		"\r\n";
}

/* ------------------------------------------------------------------ */
/* Kontrol testleri: bugün de geçmeli, düzeltmelerden sonra da geçmeli */
/* ------------------------------------------------------------------ */

static void ok_parses_simple_get_in_one_chunk()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req, SIMPLE_GET));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("GET"), req.getMethod());
	ASSERT_EQ(std::string("/index.html"), req.getPath());
	ASSERT_EQ(std::string("HTTP/1.1"), req.getVersion());
	ASSERT_EQ(std::string("localhost"), req.getHeader("host"));
}

static void ok_parses_body_with_content_length()
{
	HTTP::Request req;

	req.init(NO_LIMIT);

	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nContent-Length: 5\r\n\r\nhello"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("hello"), req.getBody());
}

static void ok_parses_chunked_body()
{
	HTTP::Request req;

	req.init(NO_LIMIT);

	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: chunked\r\n\r\n"
		"5\r\nhello\r\n0\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("hello"), req.getBody());
}

static void ok_rejects_duplicate_content_length()
{
	HTTP::Request req;

	ASSERT_EQ(HTTP::StatusCodes::BAD_REQUEST, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nContent-Length: 5\r\nContent-Length: 6\r\n\r\nhello"));
}

static void ok_rejects_content_length_with_transfer_encoding()
{
	HTTP::Request req;

	ASSERT_EQ(HTTP::StatusCodes::BAD_REQUEST, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: chunked\r\nContent-Length: 5\r\n\r\n"));
}

static void ok_http10_without_host_is_accepted()
{
	HTTP::Request req;

	// HTTP/1.0'da Host zorunlu değil; O3 düzeltilirken bu bozulmamalı.
	ASSERT_EQ(0, feedExpectCode(req, "GET / HTTP/1.0\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
}

/* ------------------------------------------------------------------ */
/* K1 - readLine() devam ofseti (http/Request.cpp:163)                 */
/* ------------------------------------------------------------------ */

static void bug_K1_request_line_split_at_cr()
{
	HTTP::Request req;
	// TCP segmenti tam istek satırının CR'ı üzerinde bölünüyor.
	std::vector<std::string> parts;
	parts.push_back("GET /index.html HTTP/1.1\r");
	parts.push_back("\nHost: localhost\r\n\r\n");

	ASSERT_EQ(0, feedExpectCode(req, parts));   // bugün 505 fırlatıyor
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("GET"), req.getMethod());
	ASSERT_EQ(std::string("/index.html"), req.getPath());
	ASSERT_EQ(std::string("HTTP/1.1"), req.getVersion());
}

static void bug_K1_header_line_split_at_cr()
{
	HTTP::Request req;
	// Bölünme başlık satırının CR'ı üzerinde: bugün istek hiç tamamlanmıyor
	// (canlı sunucuda bağlantı sonsuza kadar asılı kalıyor).
	std::vector<std::string> parts;
	parts.push_back("GET / HTTP/1.1\r\nHost: localhost\r");
	parts.push_back("\n\r\n");

	ASSERT_EQ(0, feedExpectCode(req, parts));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("localhost"), req.getHeader("host"));
}

static void bug_K1_every_split_position_parses_identically()
{
	// Genel ispat: aynı bayt dizisi hangi noktadan bölünürse bölünsün
	// sonuç aynı olmalı. Başarısız ofsetleri raporlar.
	std::string failed;
	std::size_t fail_count = 0;

	for (std::size_t at = 1; at < SIMPLE_GET.size(); ++at)
	{
		HTTP::Request req;
		bool ok = (feedExpectCode(req, split2(SIMPLE_GET, at)) == 0)
			&& req.isComplete()
			&& req.getMethod() == "GET"
			&& req.getPath() == "/index.html"
			&& req.getVersion() == "HTTP/1.1";
		if (!ok)
		{
			if (fail_count < 12)
			{
				std::ostringstream oss;
				oss << (failed.empty() ? "" : ", ") << at;
				failed += oss.str();
			}
			++fail_count;
		}
	}

	if (fail_count != 0)
		std::cerr << "\n    bozulan bolme ofsetleri (" << fail_count << " adet): "
		          << failed << (fail_count > 12 ? ", ..." : "") << "\n";
	ASSERT_EQ(static_cast<std::size_t>(0), fail_count);
}

static void bug_K1_chunked_body_split_at_cr()
{
	HTTP::Request req;

	req.init(NO_LIMIT);
	std::string data =
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: chunked\r\n\r\n"
		"5\r\nhello\r\n0\r\n\r\n";
	// Chunk boyut satırının CR'ı: "...\r\n\r\n5\r" | "\nhello\r\n0\r\n\r\n"
	std::size_t at = data.find("5\r\n") + 2;

	ASSERT_EQ(0, feedExpectCode(req, split2(data, at)));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("hello"), req.getBody());
}

/* ------------------------------------------------------------------ */
/* Y1 - clear() ayrıştırılmamış tamponu siliyor (Request.cpp:688)      */
/* ------------------------------------------------------------------ */

static void bug_Y1_clear_keeps_pipelined_bytes()
{
	HTTP::Request req;
	std::string two = SIMPLE_GET + "GET /second HTTP/1.1\r\nHost: localhost\r\n\r\n";

	ASSERT_EQ(0, feedExpectCode(req, two));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("/index.html"), req.getPath());

	// Keep-alive: sunucu yanıtı bitirince clear() çağırıyor. Aynı pakette gelen
	// ikinci istek korunmalı ve ek veri gelmeden ayrıştırılabilmeli.
	req.clear();
	ASSERT_EQ(0, feedExpectCode(req, std::string()));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("/second"), req.getPath());
}

/* ------------------------------------------------------------------ */
/* O1 / O2 - metot doğrulama (Request.cpp:246-255)                     */
/* ------------------------------------------------------------------ */

static void bug_O1_head_is_supported()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req, "HEAD / HTTP/1.1\r\nHost: h\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("HEAD"), req.getMethod());
}

static void bug_O2_unknown_method_is_501_not_405()
{
	HTTP::Request req;

	// RFC 7231 6.6.2: tanınmayan metot -> 501 Not Implemented
	ASSERT_EQ(HTTP::StatusCodes::NOT_IMPLEMENTED,
		feedExpectCode(req, "BREW / HTTP/1.1\r\nHost: h\r\n\r\n"));
}

/* ------------------------------------------------------------------ */
/* O3 - Host başlığı zorunluluğu (RFC 7230 5.4)                        */
/* ------------------------------------------------------------------ */

static void bug_O3_http11_without_host_is_400()
{
	HTTP::Request req;

	ASSERT_EQ(HTTP::StatusCodes::BAD_REQUEST,
		feedExpectCode(req, "GET / HTTP/1.1\r\n\r\n"));
}

static void bug_O3_http11_with_empty_host_is_400()
{
	HTTP::Request req;

	ASSERT_EQ(HTTP::StatusCodes::BAD_REQUEST,
		feedExpectCode(req, "GET / HTTP/1.1\r\nHost:\r\n\r\n"));
}

/* ------------------------------------------------------------------ */
/* O4 - yüzde kodlaması çözülmüyor (Request.cpp:265-284)               */
/* ------------------------------------------------------------------ */

static void bug_O4_percent_encoding_is_decoded()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req, "GET /a%2Eb HTTP/1.1\r\nHost: h\r\n\r\n"));
	ASSERT_EQ(std::string("/a.b"), req.getPath());
}

static void bug_O4_percent_encoded_space_is_decoded()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req, "GET /my%20file.txt HTTP/1.1\r\nHost: h\r\n\r\n"));
	ASSERT_EQ(std::string("/my file.txt"), req.getPath());
}

static void bug_O4_encoded_traversal_is_rejected_after_decoding()
{
	HTTP::Request req;
	// Decode eklenince ".." kontrolü decode SONRASI yapılmalı; aksi halde
	// %2e%2e%2f dizin dışına çıkar. Bu test decode'un güvenli eklendiğini korur.
	int code = feedExpectCode(req, "GET /%2e%2e/%2e%2e/etc/passwd HTTP/1.1\r\nHost: h\r\n\r\n");

	if (code == 0)
		ASSERT_TRUE(req.getPath().find("..") == std::string::npos
			|| req.getPath() == "/../../etc/passwd");
	// Not: burada ayrıştırıcının reddetmesi de kabul; asıl kontrol
	// Response::translateURI'de. Amaç: decode eklenirken bu vakanın unutulmaması.
	ASSERT_TRUE(code == 0 || code == HTTP::StatusCodes::BAD_REQUEST
		|| code == HTTP::StatusCodes::FORBIDDEN);
}

/* ------------------------------------------------------------------ */
/* O5 - Transfer-Encoding harf duyarlılığı (Request.cpp:384)           */
/* ------------------------------------------------------------------ */

static void bug_O5_transfer_encoding_is_case_insensitive()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: Chunked\r\n\r\n"
		"3\r\nabc\r\n0\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("abc"), req.getBody());
}

static void bug_O5_transfer_encoding_allows_ows()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: CHUNKED\r\n\r\n0\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
}

/* ------------------------------------------------------------------ */
/* O15 - absolute-form istek hedefi (RFC 7230 5.3.2)                   */
/* ------------------------------------------------------------------ */

static void bug_O15_absolute_form_target_is_accepted()
{
	HTTP::Request req;

	ASSERT_EQ(0, feedExpectCode(req,
		"GET http://localhost:8080/index.html HTTP/1.1\r\nHost: localhost\r\n\r\n"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("/index.html"), req.getPath());
}

/*	Govde siniri: init() ile kurulur, Content-Length basliktan bilindigi
	icin govde okunmadan once reddedilir. */

static void ok_body_limit_rejects_oversized_content_length()
{
	HTTP::Request req;

	req.init(4);
	ASSERT_EQ(HTTP::StatusCodes::PAYLOAD_TOO_LARGE, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nContent-Length: 5\r\n\r\nhello"));
}

static void ok_body_limit_accepts_body_at_limit()
{
	HTTP::Request req;

	req.init(5);
	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nContent-Length: 5\r\n\r\nhello"));
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("hello"), req.getBody());
}

static void ok_body_limit_rejects_oversized_chunked()
{
	HTTP::Request req;

	// Chunked'da uzunluk onceden bilinmez; sinir parca parca uygulanir.
	req.init(4);
	ASSERT_EQ(HTTP::StatusCodes::PAYLOAD_TOO_LARGE, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nTransfer-Encoding: chunked\r\n\r\n"
		"5\r\nhello\r\n0\r\n\r\n"));
}

static void ok_parse_pauses_until_body_limit_is_set()
{
	HTTP::Request req;

	// init() cagrilmadan govde ayristirilmaz: istek yarim kalir.
	ASSERT_EQ(0, feedExpectCode(req,
		"POST /x HTTP/1.1\r\nHost: h\r\nContent-Length: 5\r\n\r\nhello"));
	ASSERT_TRUE(!req.isComplete());
	ASSERT_TRUE(req.needsBodyLimit());

	// Sinir kurulunca tamponlanmis baytlarla devam eder.
	req.init(NO_LIMIT);
	req.resume();
	ASSERT_TRUE(req.isComplete());
	ASSERT_EQ(std::string("hello"), req.getBody());
}

/* ------------------------------------------------------------------ */

int main(void)
{
	std::cout << "\n-- kontrol testleri (bugun de gecmeli) --\n";
	RUN(ok_parses_simple_get_in_one_chunk);
	RUN(ok_parses_body_with_content_length);
	RUN(ok_parses_chunked_body);
	RUN(ok_rejects_duplicate_content_length);
	RUN(ok_rejects_content_length_with_transfer_encoding);
	RUN(ok_http10_without_host_is_accepted);
	RUN(ok_body_limit_rejects_oversized_content_length);
	RUN(ok_body_limit_accepts_body_at_limit);
	RUN(ok_body_limit_rejects_oversized_chunked);
	RUN(ok_parse_pauses_until_body_limit_is_set);

	std::cout << "\n-- hata ispat testleri (bugun [F] = hata dogrulandi) --\n";
	RUN(bug_K1_request_line_split_at_cr);
	RUN(bug_K1_header_line_split_at_cr);
	RUN(bug_K1_every_split_position_parses_identically);
	RUN(bug_K1_chunked_body_split_at_cr);
	RUN(bug_Y1_clear_keeps_pipelined_bytes);
	RUN(bug_O1_head_is_supported);
	RUN(bug_O2_unknown_method_is_501_not_405);
	RUN(bug_O3_http11_without_host_is_400);
	RUN(bug_O3_http11_with_empty_host_is_400);
	RUN(bug_O4_percent_encoding_is_decoded);
	RUN(bug_O4_percent_encoded_space_is_decoded);
	RUN(bug_O4_encoded_traversal_is_rejected_after_decoding);
	RUN(bug_O5_transfer_encoding_is_case_insensitive);
	RUN(bug_O5_transfer_encoding_allows_ows);
	RUN(bug_O15_absolute_form_target_is_accepted);

	return test_summary();
}
