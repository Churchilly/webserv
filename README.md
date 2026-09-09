*This project has been created as part of the 42 curriculum by btuncer, yusudemi, hsamir.*

# webserv

## Description

`webserv` is a non-blocking HTTP/1.1 server written from scratch in C++98,
built around a single system call for I/O multiplexing (`epoll`) and a
pre-forked worker model — no external HTTP or networking library is used.

The goal of the project is to understand the HTTP protocol and the mechanics
of a real web server well enough to reimplement the parts that matter:
parsing raw request bytes off a socket, routing them against an
nginx-inspired config file, serving static files, running CGI scripts,
handling uploads, and keeping every connection non-blocking end to end so
that one slow or malicious client can never stall the others.

### Features

- **HTTP/1.1**: request-line, header, and body parsing done by hand against
  [RFC 7230](https://datatracker.ietf.org/doc/html/rfc7230); `Content-Length`
  and `Transfer-Encoding: chunked` bodies, keep-alive, pipelining.
- **Static file serving**: GET/DELETE on regular files, directory listing
  (`autoindex`), configurable index files, redirects.
- **CGI/1.1**: any interpreter (PHP, Python, Bash, …) mapped per file
  extension via `cgi_pass`, run per [RFC 3875](https://datatracker.ietf.org/doc/html/rfc3875)
  — full meta-variable set (`PATH_INFO`, `QUERY_STRING`, `HTTP_*`, …),
  streamed request body, non-blocking pipes, an idle timeout that kills a
  stalled script without punishing one that is still legitimately streaming.
- **File uploads**: raw-body uploads to a configured directory via POST.
- **Sessions/cookies**: a minimal cookie-based session id, exposed to CGI as
  an environment variable.
- **Multiple virtual servers**: any number of `server` blocks, matched by
  `listen` address/port and `server_name` (Host header).
- **Custom error pages** per status code, sane built-in defaults otherwise.
- **Config-driven `client_max_body_size`**, with per-route overrides.

## Instructions

### Compilation

```sh
make                      # -Wall -Wextra -Werror -std=c++98, no external deps
```

`make clean` / `make fclean` / `make re` behave as usual. No installation
step or third-party dependency is required beyond a C++98 compiler and a
Linux kernel with `epoll`.

### Execution

```sh
./webserv [config_file]   # defaults to conf/default.conf
```

The binary takes at most one argument: a path to a config file. See
[Configuration](#configuration) below for its syntax.

### Testing

```sh
cd tests && make run-bugs        # unit + integration suite (~60s)
cd tests && make run-bugs-quick  # skips the slow ones (~10s)
```

`tests/http/` and `tests/parser/`/`tests/builder/` are self-contained unit
kits (no socket needed) built with `-Werror`; `tests/integration/webserv_it.py`
spins up the real binary and talks HTTP to it over a raw socket, stdlib only.

## Configuration

The config file uses an nginx-inspired block syntax:

```
server {
	listen 127.0.0.1:8080;
	server_name example.local;
	client_max_body_size 1048576;

	route / {
		alias ./www;
		index index.html;
		autoindex on;
		allow_methods GET;
	}

	route /cgi-bin {
		alias ./cgi-bin;
		cgi_pass .py /usr/bin/python3;
		allow_methods GET POST;
	}

	route /upload {
		alias ./uploads;
		upload_enable on;
		upload_store ./uploads;
		allow_methods POST DELETE;
	}

	error {
		status 404 ./errors/404.html;
	}
}
```

Grammar (see `config/parser/`):

```
root      = directive+
directive = WORD arg* ( ";" | "{" directive* "}" )
arg       = WORD | STRING
```

### Directive reference

| Directive              | Context       | Args | Meaning                                             |
|-------------------------|---------------|------|------------------------------------------------------|
| `listen`                | server        | 1    | `ip:port` to bind                                     |
| `server_name`           | server        | 1+   | Host header value(s) this block answers to           |
| `client_max_body_size`  | server, route | 1    | Byte cap on request bodies (route overrides server)   |
| `route`                 | server        | 1    | URI prefix this block handles                        |
| `alias`                 | route         | 1    | Filesystem directory the prefix maps to               |
| `index`                 | route         | 1    | File served for a directory request                  |
| `autoindex`             | route         | 1    | `on`/`off` — generate a directory listing              |
| `allow_methods`         | route         | 1+   | Methods permitted on this route                       |
| `cgi_pass`               | route         | 2    | `.extension /path/to/interpreter`                      |
| `upload_enable`          | route         | 1    | `on`/`off` — allow POST to write into `alias`           |
| `upload_store`           | route         | 1    | Directory uploaded files are written to                |
| `redirect`               | route         | 2    | `301|302 target-url`                                   |
| `error`                 | server        | 0    | Block of `status` overrides                            |
| `status`                | error         | 2+   | `code /path/to/page.html`                              |

Config parsing is table-driven: every directive is registered once in
`config/directive/DirectiveRegistry.cpp` with its argument count and which
children it accepts, and the parser/builder validate against that schema
instead of hand-rolling checks per directive.

## Architecture

```
Master (conf parsed once)
  └─ fork() × N workers
        each worker: its own epoll instance, its own pool of
        pre-allocated client slots, no shared state with its siblings

socket → Tokenizer/Lexer → Parser → DirectiveRegistry (schema check) → Builder → Config
socket → Request (lexer + parser in one) → Response → epoll-driven write-out
```

- **Process model**: the `Master` reads and validates the config once, then
  `fork()`s a fixed number of worker processes and restarts any that die.
  Each worker owns a single `epoll` instance and never touches another
  worker's file descriptors — this is what a `fork()`ed process gives you
  for free, so there is no locking anywhere in the request path.
- **Event loop**: one `epoll_wait` per worker, strictly non-blocking sockets,
  level-triggered. A client, once accepted, is driven purely by
  `EPOLLIN`/`EPOLLOUT`/`EPOLLHUP`/`EPOLLERR`/`EPOLLRDHUP` — no thread ever
  blocks on a socket, a pipe, or `waitpid()`.
- **CGI**: a matched `cgi_pass` forks, `dup2()`s two pipes onto the child's
  stdin/stdout, and hands the parent's ends to the same event loop as any
  other fd. The child is reaped through `waitpid(..., WNOHANG)` polled from
  the event loop rather than a blocking wait, and a script is only killed
  after it goes *idle* for `CGI_TIMEOUT_SECONDS` — measuring total run time
  instead would kill a CGI that is still correctly streaming a large body.
- **Closing a connection**: closing a socket that still has unread bytes
  sitting in the kernel's receive buffer makes Linux answer with an RST,
  which silently discards whatever response had already been written into
  the send buffer — the client never sees the very error page telling it why
  the connection ended. The server instead does a lingering close in that
  case (`shutdown(SHUT_WR)`, drain and discard the peer's tail until its FIN
  arrives or a short timeout passes, only then `close()`), the same
  technique nginx uses for the same reason.

## Known limitations

- `PUT` and `OPTIONS` are accepted by the request-line parser but not routed
  to a handler; only `GET`, `POST`, `DELETE`, and `TRACE` are implemented.
- No configuration reload at runtime (`SIGHUP`) — a config change needs a
  restart.

## Resources

### Classic references

**Protocol specifications**
- [RFC 7230](https://datatracker.ietf.org/doc/html/rfc7230) — HTTP/1.1 message syntax and routing
- [RFC 3875](https://datatracker.ietf.org/doc/html/rfc3875) — The Common Gateway Interface (CGI)
- [RFC 1945](https://www.rfc-editor.org/rfc/pdfrfc/rfc1945.txt.pdf) / [RFC 2068](https://datatracker.ietf.org/doc/html/rfc2068) — earlier HTTP versions, for context
- [OWASP: Testing for HTTP Request Smuggling](https://owasp.org/www-project-web-security-testing-guide/latest/4-Web_Application_Security_Testing/07-Input_Validation_Testing/16-Testing_for_HTTP_Request_Smuggling) — chunked-encoding edge cases and attacks
- [List of HTTP status codes](https://en.wikipedia.org/wiki/List_of_HTTP_status_codes)
- [MDN: Evolution of HTTP](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Evolution_of_HTTP)

**Networking / systems background**
- Stevens, *UNIX Network Programming, Volume 1*
- Beej's Guide to Network Programming — https://beej.us/guide/bgnet/html/
- Kegel, *The C10K problem* — https://www.kegel.com/c10k.html
- Kurose & Ross, *Computer Networking: A Top-Down Approach*

**Prior art referenced for specific mechanisms**
- nginx source, `ngx_http_parse.c` — chunked-body parser shape
- [nginx signal handling](https://nginx.org/en/docs/control.html) — master/worker signal contract this project's `Signal` class is modeled after
- nginx's `lingering_close` — the connection-close technique described above

**C++ technique references**
- Sutter & Alexandrescu, *C++ Coding Standards*, Item 74 — top-level exception handling as the shutdown/logging path
- [cppreference: std::optional](https://en.cppreference.com/w/cpp/utility/optional) — model for the hand-rolled `Optional<T>` (this is C++98, no `<optional>`)
- [Generic programming & exception-safe cleanup](https://web-archive.notion.site/generic-programming-exception-safe-code-clean-361ca004d8bc805c8d0cdfcb007e8db7) — model for `ScopeGuard<T>`
- [Table-driven methods](https://www.d.umn.edu/~gshute/softeng/table-driven.html) — the schema-registry approach to config-directive validation
- [cppreference: std::getline](https://en.cppreference.com/w/cpp/string/basic_string/getline) — failbit/eof semantics used by the config tokenizer

### Use of AI

AI (Claude Code) was used during development as a debugging and
pair-programming aid: diagnosing hard-to-reproduce runtime bugs (a
concurrency crash in the CGI/epoll path, a CPU-spin bug in static-file
serving, a path-traversal hole, session handling issues, a connection-reset
bug traced to Linux's RST-on-close behavior), proposing fixes, and running
verification (`siege`, `valgrind`, the official 42 tester) after each change.
The core HTTP/CGI/config-parsing logic itself was designed and written by
the team; AI was not used to generate that from scratch.
