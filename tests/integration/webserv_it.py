#!/usr/bin/env python3
"""
webserv entegrasyon / hata ispat testleri.

Her test DOGRU davranisi iddia eder. Bugun [F] veren her test BUGS.md icindeki
ilgili bulgunun canli ispatidir; hata duzeltilince [+] olmalidir.

Kullanim:
    python3 tests/integration/webserv_it.py            # hepsi (~45 sn)
    python3 tests/integration/webserv_it.py --quick    # yavas testler haric (~8 sn)
    python3 tests/integration/webserv_it.py -k K2      # sadece adinda K2 gecenler

Cikis kodu: hata ispat testlerinden en az biri [F] ise 1, hepsi [+] ise 0.
Harici bagimlilik yok (yalnizca Python 3 stdlib).
"""

import os
import re
import resource
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import time

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
BINARY = os.path.join(REPO, "webserv")

RESET, RED, GREEN, DIM = "\033[0m", "\033[31m", "\033[32m", "\033[2m"
if not sys.stdout.isatty():
    RESET = RED = GREEN = DIM = ""


# --------------------------------------------------------------------------
# kucuk yardimcilar
# --------------------------------------------------------------------------

class Fail(Exception):
    """Bir iddia tutmadi -> hata hala mevcut."""


def check(cond, msg):
    if not cond:
        raise Fail(msg)


def free_port():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


def send_raw(port, payload, read_timeout=3.0, delays=None, half_close=False):
    """Ham baytlari gonderir, baglanti kapanana / zaman asimina kadar okur.

    payload: bytes  veya  parcalar listesi (araya delays[i] saniye beklenir)
    Doner: (data, timed_out)
    """
    parts = payload if isinstance(payload, list) else [payload]
    s = socket.create_connection(("127.0.0.1", port), timeout=5)
    try:
        for i, part in enumerate(parts):
            s.sendall(part)
            if delays and i < len(delays):
                time.sleep(delays[i])
        if half_close:
            s.shutdown(socket.SHUT_WR)
        s.settimeout(read_timeout)
        data, timed_out = b"", False
        try:
            while True:
                chunk = s.recv(65536)
                if not chunk:
                    break
                data += chunk
        except socket.timeout:
            timed_out = True
        return data, timed_out
    finally:
        s.close()


def get(port, path, extra_headers="", method="GET", body=b"", read_timeout=3.0):
    req = "%s %s HTTP/1.1\r\nHost: localhost\r\n%s" % (method, path, extra_headers)
    if body:
        req += "Content-Length: %d\r\n" % len(body)
    req += "\r\n"
    return send_raw(port, req.encode() + body, read_timeout=read_timeout)


def status_of(data):
    """Yanitin durum kodu; yanit yoksa None."""
    if not data.startswith(b"HTTP/"):
        return None
    try:
        return int(data.split(b" ", 2)[1])
    except (IndexError, ValueError):
        return None


def split_response(data):
    head, _, body = data.partition(b"\r\n\r\n")
    return head.decode("latin-1"), body


def header_value(head, name):
    for line in head.split("\r\n")[1:]:
        if line.lower().startswith(name.lower() + ":"):
            return line.split(":", 1)[1].strip()
    return None


def cpu_ticks(pids):
    total = {}
    for pid in pids:
        try:
            with open("/proc/%d/stat" % pid) as fh:
                f = fh.read().split()
            total[pid] = int(f[13]) + int(f[14])
        except (OSError, IndexError, ValueError):
            pass
    return total


# --------------------------------------------------------------------------
# sunucu kumanda
# --------------------------------------------------------------------------

class Server(object):
    def __init__(self, conf_path, nofile=None):
        self.conf_path = conf_path
        self.nofile = nofile
        self.proc = None

    def start(self, port):
        preexec = None
        if self.nofile is not None:
            limit = self.nofile

            def preexec():                      # noqa: E306
                resource.setrlimit(resource.RLIMIT_NOFILE, (limit, limit))

        self.proc = subprocess.Popen(
            [BINARY, self.conf_path], cwd=REPO,
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            preexec_fn=preexec, start_new_session=True)

        deadline = time.time() + 5
        while time.time() < deadline:
            try:
                socket.create_connection(("127.0.0.1", port), timeout=0.3).close()
                return self
            except OSError:
                if self.proc.poll() is not None:
                    raise RuntimeError("webserv %s ile cikti" % self.proc.returncode)
                time.sleep(0.05)
        raise RuntimeError("webserv %d portunda dinlemeye baslamadi" % port)

    def worker_pids(self):
        try:
            out = subprocess.check_output(
                ["pgrep", "-P", str(self.proc.pid)]).decode().split()
            return [int(p) for p in out]
        except (subprocess.CalledProcessError, OSError):
            return []

    def stop(self):
        if self.proc and self.proc.poll() is None:
            try:
                os.killpg(os.getpgid(self.proc.pid), signal.SIGKILL)
            except OSError:
                pass
            self.proc.wait(timeout=5)


# --------------------------------------------------------------------------
# test ortami
# --------------------------------------------------------------------------

XSS_NAME = "<img src=x onerror=alert(1)>.txt"   # '/' dosya adinda kullanilamaz

CGI_ENV = """#!/usr/bin/env python3
import os
print("Content-Type: text/plain")
print()
for k in ("PATH_INFO", "SCRIPT_NAME", "QUERY_STRING", "REQUEST_METHOD"):
    print("%s=%s" % (k, os.environ.get(k, "<unset>")))
"""

CGI_STATUS = """#!/usr/bin/env python3
print("Status: 404 Not Found")
print("Content-Type: text/plain")
print()
print("yok")
"""

CGI_SLEEP = """#!/usr/bin/env python3
import time
time.sleep(60)
print("Content-Type: text/plain")
print()
"""


class Sandbox(object):
    """Gecici docroot + config + CGI betikleri."""

    def __init__(self):
        self.dir = tempfile.mkdtemp(prefix="webserv-it-")
        self.port = free_port()

        self.docroot = os.path.join(self.dir, "www")
        self.listing = os.path.join(self.docroot, "listing")
        self.noindex = os.path.join(self.docroot, "noindex")
        self.uploads = os.path.join(self.dir, "uploads")
        self.cgi = os.path.join(self.dir, "cgi")
        self.errors = os.path.join(self.dir, "errors")
        for d in (self.docroot, self.listing, self.noindex,
                  self.uploads, self.cgi, self.errors):
            os.makedirs(d)

        self._write(os.path.join(self.docroot, "index.html"), "<h1>root</h1>\n")
        self._write(os.path.join(self.docroot, "a.b"), "nokta\n")
        self._write(os.path.join(self.docroot, "my file.txt"), "bosluk\n")
        self._write(os.path.join(self.listing, XSS_NAME), "xss\n")
        self._write(os.path.join(self.listing, "duz.txt"), "duz\n")
        # noindex/: index.html YOK ama route'ta index tanimli + autoindex on
        self._write(os.path.join(self.noindex, "dosya.txt"), "dosya\n")

        self._write(os.path.join(self.errors, "404.html"), "OZEL404\n")
        self._write(os.path.join(self.errors, "400.html"), "OZEL400\n")
        self._write(os.path.join(self.errors, "413.html"), "OZEL413\n")

        self._write(os.path.join(self.cgi, "env.py"), CGI_ENV, mode=0o755)
        self._write(os.path.join(self.cgi, "status.py"), CGI_STATUS, mode=0o755)
        self._write(os.path.join(self.cgi, "sleep.py"), CGI_SLEEP, mode=0o755)

        self.conf = os.path.join(self.dir, "webserv.conf")
        self._write(self.conf, self._config())

    def _write(self, path, text, mode=0o644):
        with open(path, "w") as fh:
            fh.write(text)
        os.chmod(path, mode)

    def _config(self):
        return """server {{
	listen 127.0.0.1:{port};
	server_name localhost;
	client_max_body_size 200;

	error {{
		status 404 {errors}/404.html;
		status 400 {errors}/400.html;
		status 413 {errors}/413.html;
	}}

	route / {{
		alias {docroot};
		index index.html;
		autoindex on;
		allow_methods GET POST DELETE;
	}}

	route /listing {{
		alias {listing};
		autoindex on;
		allow_methods GET;
	}}

	route /noindex {{
		alias {noindex};
		index index.html;
		autoindex on;
		allow_methods GET;
	}}

	route /up {{
		upload_enable on;
		upload_store {uploads};
		allow_methods POST;
	}}

	route /cgi {{
		alias {cgi};
		cgi_pass .py /usr/bin/python3;
		allow_methods GET POST;
	}}

	route /nocgi {{
		alias {cgi};
		allow_methods GET;
	}}
}}
""".format(port=self.port, docroot=self.docroot, listing=self.listing,
           noindex=self.noindex, uploads=self.uploads, cgi=self.cgi,
           errors=self.errors)

    def cleanup(self):
        shutil.rmtree(self.dir, ignore_errors=True)


# --------------------------------------------------------------------------
# testler  (ok_* = kontrol, bug_* = hata ispati)
# --------------------------------------------------------------------------

TESTS = []


def test(name, slow=False):
    def deco(fn):
        TESTS.append((name, fn, slow))
        return fn
    return deco


# ---- kontrol testleri ----------------------------------------------------

@test("ok_serves_static_index")
def _(sb, srv):
    data, _ = get(sb.port, "/")
    check(status_of(data) == 200, "beklenen 200, gelen %s" % status_of(data))
    check(b"<h1>root</h1>" in data, "govde index.html degil")


@test("ok_missing_file_is_404")
def _(sb, srv):
    data, _ = get(sb.port, "/yok.html")
    check(status_of(data) == 404, "beklenen 404, gelen %s" % status_of(data))


@test("ok_custom_error_page_on_404")
def _(sb, srv):
    # process() icinden atilan hatada _config biliniyor -> ozel sayfa calisiyor
    data, _ = get(sb.port, "/yok.html")
    check(b"OZEL404" in data, "ozel 404 sayfasi kullanilmadi")


@test("ok_cgi_runs_and_returns_output")
def _(sb, srv):
    data, _ = get(sb.port, "/cgi/env.py?x=1", read_timeout=5)
    check(status_of(data) == 200, "beklenen 200, gelen %s" % status_of(data))
    check(b"REQUEST_METHOD=GET" in data, "CGI ciktisi yok")


@test("ok_upload_writes_file")
def _(sb, srv):
    data, _ = get(sb.port, "/up/kucuk.txt", method="POST", body=b"x" * 100)
    check(status_of(data) == 201, "beklenen 201, gelen %s" % status_of(data))
    check(os.path.exists(os.path.join(sb.uploads, "kucuk.txt")), "dosya yazilmadi")


@test("ok_cgi_timeout_returns_504", slow=True)
def _(sb, srv):
    t0 = time.time()
    data, _ = get(sb.port, "/cgi/sleep.py", read_timeout=25)
    check(status_of(data) == 504, "beklenen 504, gelen %s" % status_of(data))
    check(time.time() - t0 < 20, "504 cok gec dondu")


# ---- K1: readLine() devam ofseti ----------------------------------------

@test("bug_K1_request_line_split_at_cr")
def _(sb, srv):
    data, _ = send_raw(sb.port,
                       [b"GET / HTTP/1.1\r", b"\nHost: localhost\r\n\r\n"],
                       delays=[0.15])
    check(status_of(data) == 200,
          "istek satiri CR uzerinde bolundu; 200 yerine %s dondu "
          "(surum satiri yanlis ayrisiyor)" % status_of(data))


@test("bug_K1_header_split_at_cr_does_not_hang")
def _(sb, srv):
    data, timed_out = send_raw(sb.port,
                               [b"GET / HTTP/1.1\r\nHost: localhost\r", b"\n\r\n"],
                               delays=[0.15], read_timeout=3.0)
    check(not (timed_out and not data), "baglanti asili kaldi: hic yanit gelmedi")
    check(status_of(data) == 200, "beklenen 200, gelen %s" % status_of(data))


@test("bug_K1_all_split_positions_behave_identically", slow=True)
def _(sb, srv):
    # Connection: close -> sunucu yaniti bitirince kapatir, recv beklemez
    req = b"GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n"
    broken = []
    for at in range(1, len(req)):
        data, _ = send_raw(sb.port, [req[:at], req[at:]],
                           delays=[0.02], read_timeout=1.5)
        if status_of(data) != 200:
            broken.append("%d(%s)" % (at, status_of(data)))
    check(not broken, "su bolme ofsetlerinde 200 disi sonuc: %s" % ", ".join(broken))


# ---- K2: client_max_body_size --------------------------------------------

@test("bug_K2_body_limit_enforced_for_small_body")
def _(sb, srv):
    # kontrol: bellekteki govde icin limit calisiyor (bugun de gecer)
    data, _ = get(sb.port, "/up/kucuk2.txt", method="POST", body=b"y" * 500)
    check(status_of(data) == 413, "beklenen 413, gelen %s" % status_of(data))


@test("bug_K2_body_limit_enforced_for_on_disk_body")
def _(sb, srv):
    # 64 KB ustu govde diske aliniyor; ::stat() donus degeri boyut sanildigi
    # icin limit kontrolu tamamen atlaniyor (Response.cpp:450).
    target = os.path.join(sb.uploads, "buyuk.txt")
    data, _ = get(sb.port, "/up/buyuk.txt", method="POST", body=b"z" * 100000,
                  read_timeout=5)
    st = status_of(data)
    check(st == 413,
          "client_max_body_size 200 iken 100 KB govde %s dondu; dosya %s"
          % (st, "YAZILDI" if os.path.exists(target) else "yazilmadi"))


# ---- K4: zaman asimi -----------------------------------------------------

IDLE_TIMEOUT = float(os.environ.get("WEBSERV_TEST_IDLE_TIMEOUT", "20"))


@test("bug_K4_idle_connection_is_closed", slow=True)
def _(sb, srv):
    s = socket.create_connection(("127.0.0.1", sb.port), timeout=5)
    try:
        s.settimeout(IDLE_TIMEOUT)
        t0 = time.time()
        try:
            closed = (s.recv(64) == b"")
        except socket.timeout:
            closed = False
        check(closed,
              "hic veri gondermeyen baglanti %.0f sn sonra hala acik "
              "(istek zaman asimi yok)" % (time.time() - t0))
    finally:
        s.close()


@test("bug_K4_partial_request_times_out", slow=True)
def _(sb, srv):
    s = socket.create_connection(("127.0.0.1", sb.port), timeout=5)
    try:
        s.sendall(b"GET / HTTP/1.1\r\nHost: localhost\r\n")  # bitmemis istek
        s.settimeout(IDLE_TIMEOUT)
        t0 = time.time()
        try:
            data = s.recv(256)
        except socket.timeout:
            data = None
        check(data is not None,
              "yarim istek %.0f sn boyunca tutuldu; 408 de gelmedi, kapanma da yok "
              "(slowloris)" % (time.time() - t0))
        check(status_of(data) in (408, None) or data == b"",
              "beklenen 408 veya kapanma, gelen %s" % status_of(data))
    finally:
        s.close()


# ---- Y1: pipelining ------------------------------------------------------

@test("bug_Y1_pipelined_requests_both_answered")
def _(sb, srv):
    req = b"GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"
    data, _ = send_raw(sb.port, req + req, read_timeout=3.0)
    n = data.count(b"HTTP/1.1 200")
    check(n == 2, "tek pakette 2 istek gonderildi, %d yanit geldi" % n)


# ---- Y2: autoindex XSS ---------------------------------------------------

@test("bug_Y2_autoindex_escapes_entry_names")
def _(sb, srv):
    data, _ = get(sb.port, "/listing/")
    check(status_of(data) == 200, "autoindex 200 dondurmedi: %s" % status_of(data))
    at = data.find(b"<img src=x")
    check(at == -1,
          "dosya adi kacisilmadan gomuldu: %r" % data[max(0, at - 25):at + 45])


@test("bug_Y2_autoindex_escapes_uri")
def _(sb, srv):
    # URI <title> ve <h1> icine yansitiliyor
    data, _ = get(sb.port, "/listing/?%3Cimg%20src=x%20onerror=alert(1)%3E")
    check(b"<img src=x" not in data, "URI kacisilmadan HTML'e yansitildi")


@test("bug_Y2_autoindex_has_body_tag")
def _(sb, srv):
    data, _ = get(sb.port, "/listing/")
    if status_of(data) == 200:
        check(b"<body" in data, "kapanis </body> var ama acilis <body> yok")


# ---- Y3: TRACE ------------------------------------------------------------

@test("bug_Y3_trace_respects_allow_methods")
def _(sb, srv):
    # hicbir route TRACE'e izin vermiyor -> 405 olmali
    data, _ = send_raw(sb.port,
                       b"TRACE / HTTP/1.1\r\nHost: localhost\r\n"
                       b"Cookie: session_id=gizli\r\n\r\n")
    st = status_of(data)
    check(st in (405, 501),
          "allow_methods TRACE icermiyor ama %s dondu (route kontrolu atlaniyor)" % st)


@test("bug_Y3_trace_does_not_reflect_cookie")
def _(sb, srv):
    data, _ = send_raw(sb.port,
                       b"TRACE / HTTP/1.1\r\nHost: localhost\r\n"
                       b"Cookie: session_id=gizli\r\n\r\n")
    check(b"gizli" not in data, "TRACE Cookie basligini geri yansitti (XST)")


# ---- Y4: protokol hatalarinda ozel hata sayfasi --------------------------

@test("bug_Y4_custom_error_page_on_parse_error")
def _(sb, srv):
    data, _ = send_raw(sb.port, b"GET / HTTP/1.1\r\nBozukBaslik\r\n\r\n")
    check(status_of(data) == 400, "beklenen 400, gelen %s" % status_of(data))
    check(b"OZEL400" in data,
          "protokol hatasinda ozel hata sayfasi kullanilmadi (_config NULL)")


@test("bug_Y4_custom_error_page_on_413")
def _(sb, srv):
    data, _ = get(sb.port, "/up/x.txt", method="POST", body=b"q" * 500)
    if status_of(data) == 413:
        check(b"OZEL413" in data, "413 icin ozel hata sayfasi kullanilmadi")


# ---- O1 / O2 / O3 / O4 / O15: HTTP uyumlulugu ----------------------------

@test("bug_O1_head_is_supported")
def _(sb, srv):
    data, _ = get(sb.port, "/", method="HEAD")
    head, body = split_response(data)
    check(status_of(data) == 200, "HEAD icin %s dondu" % status_of(data))
    check(body == b"", "HEAD yanitinda govde var: %r" % body[:40])
    check(header_value(head, "Content-Length") == "14",
          "HEAD, GET ile ayni Content-Length'i dondurmeli")


@test("bug_O2_unknown_method_is_501")
def _(sb, srv):
    data, _ = send_raw(sb.port, b"BREW / HTTP/1.1\r\nHost: localhost\r\n\r\n")
    check(status_of(data) == 501, "beklenen 501, gelen %s" % status_of(data))


@test("bug_O2_405_carries_allow_header")
def _(sb, srv):
    data, _ = get(sb.port, "/listing/", method="DELETE")
    head, _b = split_response(data)
    if status_of(data) == 405:
        check(header_value(head, "Allow") is not None,
              "405 yanitinda zorunlu Allow basligi yok")


@test("bug_O3_missing_host_is_400")
def _(sb, srv):
    data, _ = send_raw(sb.port, b"GET / HTTP/1.1\r\n\r\n")
    check(status_of(data) == 400,
          "HTTP/1.1 istegi Host'suz geldi ama %s dondu" % status_of(data))


@test("bug_O4_percent_encoded_path_resolves")
def _(sb, srv):
    data, _ = get(sb.port, "/a%2Eb")
    check(status_of(data) == 200,
          "/a%%2Eb -> a.b dosyasina cozulmeli, gelen %s" % status_of(data))


@test("bug_O4_percent_encoded_space_resolves")
def _(sb, srv):
    data, _ = get(sb.port, "/my%20file.txt")
    check(status_of(data) == 200,
          "/my%%20file.txt -> 'my file.txt' cozulmeli, gelen %s" % status_of(data))


@test("bug_O15_absolute_form_is_accepted")
def _(sb, srv):
    data, _ = send_raw(
        sb.port,
        b"GET http://localhost:%d/ HTTP/1.1\r\nHost: localhost\r\n\r\n" % sb.port)
    check(status_of(data) == 200, "absolute-form hedef %s dondu" % status_of(data))


# ---- O6 / O7: CGI --------------------------------------------------------

@test("bug_O6_cgi_status_header_sets_status_line")
def _(sb, srv):
    data, _ = get(sb.port, "/cgi/status.py", read_timeout=5)
    head, _b = split_response(data)
    check(status_of(data) == 404,
          "CGI 'Status: 404' dedi, sunucu %s dondu" % status_of(data))
    check(header_value(head, "Status") is None,
          "'Status' basligi yanittan cikarilmali (RFC 3875 6.3.3)")


@test("bug_O7_cgi_path_info_is_the_suffix")
def _(sb, srv):
    data, _ = get(sb.port, "/cgi/env.py/ekstra/yol", read_timeout=5)
    _h, body = split_response(data)
    m = re.search(rb"PATH_INFO=(.*)", body)
    check(m is not None, "CGI ciktisinda PATH_INFO yok")
    check(m.group(1).strip() == b"/ekstra/yol",
          "PATH_INFO=%r, beklenen '/ekstra/yol'" % m.group(1).strip())


@test("bug_O7_cgi_script_name_excludes_path_info")
def _(sb, srv):
    data, _ = get(sb.port, "/cgi/env.py/ekstra/yol", read_timeout=5)
    _h, body = split_response(data)
    m = re.search(rb"SCRIPT_NAME=(.*)", body)
    check(m is not None, "CGI ciktisinda SCRIPT_NAME yok")
    check(m.group(1).strip() == b"/cgi/env.py",
          "SCRIPT_NAME=%r" % m.group(1).strip())


# ---- O11 / O14 / O20: davranis -------------------------------------------

@test("bug_O11_missing_index_falls_back_to_autoindex")
def _(sb, srv):
    # /noindex: index.html yok ama autoindex on -> listeleme bekleniyor
    data, _ = get(sb.port, "/noindex/")
    check(status_of(data) == 200,
          "index dosyasi yok + autoindex on iken %s dondu" % status_of(data))
    check(b"dosya.txt" in data, "dizin listesi dondurulmedi")


@test("bug_O14_directory_without_slash_redirects")
def _(sb, srv):
    data, _ = get(sb.port, "/listing")
    head, _b = split_response(data)
    check(status_of(data) == 301,
          "/listing icin 301 bekleniyordu, gelen %s (goreli baglantilar kirilir)"
          % status_of(data))
    loc = header_value(head, "Location")
    check(loc is not None and loc.endswith("/listing/"),
          "Location basligi /listing/ olmali, gelen %r" % loc)


@test("bug_O20_script_source_is_not_disclosed")
def _(sb, srv):
    # /nocgi route'unda cgi_pass yok -> .py kaynagi duz metin olarak donuyor
    data, _ = get(sb.port, "/nocgi/env.py")
    check(b"import os" not in data,
          "cgi_pass tanimli olmayan route betigin KAYNAK KODUNU servis etti")


# ---- D2: kozmetik --------------------------------------------------------

@test("bug_D2_default_error_page_has_space_after_code")
def _(sb, srv):
    data, _ = send_raw(sb.port, b"BREW / HTTP/1.1\r\nHost: localhost\r\n\r\n")
    check(b"404Not Found" not in data and b"501Not Implemented" not in data
          and b"405Method Not Allowed" not in data,
          "varsayilan hata sayfasinda kod ile metin bitisik ('501Not Implemented')")


# --------------------------------------------------------------------------
# K3: kendi sunucu ornegini gerektiren test (dusuk fd limiti)
# --------------------------------------------------------------------------

def bug_K3_accept_failure_does_not_spin(sb):
    """accept() EMFILE ile basarisiz olunca worker %100 CPU'da donuyor mu?"""
    port = free_port()
    conf = os.path.join(sb.dir, "lowfd.conf")
    with open(conf, "w") as fh:
        fh.write("server {\n\tlisten 127.0.0.1:%d;\n\troute / {\n"
                 "\t\talias %s;\n\t\tallow_methods GET;\n\t}\n}\n"
                 % (port, sb.docroot))

    srv = Server(conf, nofile=64).start(port)
    socks = []
    try:
        for _ in range(200):
            try:
                socks.append(socket.create_connection(("127.0.0.1", port), timeout=2))
            except OSError:
                break

        pids = srv.worker_pids()
        check(pids, "worker prosesleri bulunamadi")
        before = cpu_ticks(pids)
        time.sleep(3.0)
        after = cpu_ticks(pids)

        hz = os.sysconf("SC_CLK_TCK")
        hot = [(p, (after.get(p, 0) - before[p]) / 3.0 / hz * 100) for p in before]
        hot = [(p, pct) for p, pct in hot if pct > 50]
        check(not hot,
              "accept() basarisizken worker mesgul dongude: %s"
              % ", ".join("pid %d ~%%%.0f CPU" % (p, pct) for p, pct in hot))
    finally:
        for s in socks:
            s.close()
        srv.stop()


# --------------------------------------------------------------------------
# kosucu
# --------------------------------------------------------------------------

def main(argv):
    quick = "--quick" in argv
    filt = None
    if "-k" in argv:
        filt = argv[argv.index("-k") + 1]

    if not os.path.exists(BINARY):
        print("webserv binary'si yok: %s  (once 'make' calistirin)" % BINARY)
        return 2

    sb = Sandbox()
    srv = None
    passed = failed = skipped = 0
    failures = []

    try:
        srv = Server(sb.conf).start(sb.port)
        print("\nwebserv 127.0.0.1:%d  (sandbox: %s)\n" % (sb.port, sb.dir))

        selected = [(n, f, s) for (n, f, s) in TESTS if not filt or filt in n]
        for name, fn, slow in selected:
            if quick and slow:
                print("  %s[-] %s (yavas, atlandi)%s" % (DIM, name, RESET))
                skipped += 1
                continue
            try:
                fn(sb, srv)
                print("  %s[+] %s%s" % (GREEN, name, RESET))
                passed += 1
            except Fail as exc:
                print("  %s[F] %s%s\n        %s" % (RED, name, RESET, exc))
                failed += 1
                failures.append(name)
            except Exception as exc:                       # noqa: BLE001
                print("  %s[F] %s%s\n        beklenmeyen hata: %r"
                      % (RED, name, RESET, exc))
                failed += 1
                failures.append(name)

        if not filt or "K3" in filt:
            if quick:
                print("  %s[-] bug_K3_accept_failure_does_not_spin "
                      "(yavas, atlandi)%s" % (DIM, RESET))
                skipped += 1
            else:
                try:
                    bug_K3_accept_failure_does_not_spin(sb)
                    print("  %s[+] bug_K3_accept_failure_does_not_spin%s"
                          % (GREEN, RESET))
                    passed += 1
                except Fail as exc:
                    print("  %s[F] bug_K3_accept_failure_does_not_spin%s\n        %s"
                          % (RED, RESET, exc))
                    failed += 1
                    failures.append("bug_K3_accept_failure_does_not_spin")
                except Exception as exc:                   # noqa: BLE001
                    print("  %s[F] bug_K3_accept_failure_does_not_spin%s\n"
                          "        beklenmeyen hata: %r" % (RED, RESET, exc))
                    failed += 1
                    failures.append("bug_K3_accept_failure_does_not_spin")
    finally:
        if srv:
            srv.stop()
        sb.cleanup()

    print("\n%d gecti, %d BASARISIZ%s" %
          (passed, failed, (", %d atlandi" % skipped) if skipped else ""))
    if failed:
        print("\nBasarisiz her test BUGS.md'deki ilgili bulgunun ispatidir:")
        for name in failures:
            print("  - %s" % name)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
