*This project has been created as part of the 42 curriculum by pbuet, grohr, mattwint.*

# Webserv

## Description
`webserv` is a custom HTTP/1.1 web server written in C++98 for the 42 curriculum.

Project goal:
- Build a standards-oriented, event-driven web server from scratch.
- Understand low-level networking, request parsing, routing, and process handling.
- Reproduce core web server behavior (virtual hosts, static files, CGI, error pages, uploads) without using existing server frameworks.

High-level overview:
- Configuration parsing from `.conf` files (`server`, `location`, methods, limits, error pages, CGI, etc.).
- Non-blocking socket I/O with `epoll` to handle multiple clients concurrently.
- HTTP request parsing and validation.
- Request routing to static files or CGI execution.
- Response generation for success and error paths.

## Features
- HTTP/1.1 request parsing (request line, headers, body handling).
- Multiple server blocks and virtual host routing.
- Static file serving with configurable roots and indexes.
- Method handling (`GET`, `POST`, `DELETE`) depending on location rules.
- CGI execution support for dynamic endpoints.
- Custom error page support.
- Upload handling for configured routes.

## Project Structure
- `src/`: server source code (parser, router, server loop, CGI, response building, static file handling).
- `conf/`: sample and test configuration files.
- `www/`: static content and test assets.
- `cgi-bin/`: CGI scripts used for testing behavior.
- `tests/`: unit/integration and stress test utilities.

## Instructions
### Requirements
- Linux environment with `c++` (C++98), `make`, and standard POSIX APIs.

### Build
```bash
make
```

This creates the binary:
- `./webserv`

### Run
Run with default config:
```bash
./webserv
```

Run with an explicit config file:
```bash
./webserv conf/default.conf
```

Useful alternatives:
```bash
./webserv conf/tests/10_mandatory_all_features.conf
```

Cleanup:
```bash
make clean
make fclean
make re
```

## Usage Notes
- Server reads `conf/default.conf` when no argument is provided.
- Send requests with a browser, `curl`, or project test scripts (see `tests/`).
- Stop the server with `Ctrl+C`.

## Resources
Classic references related to HTTP and server behavior:
- [RFC 7230: Hypertext Transfer Protocol (HTTP/1.1): Message Syntax and Routing.](https://datatracker.ietf.org/doc/html/rfc7230)
- [RFC 7231: Hypertext Transfer Protocol (HTTP/1.1): Semantics and Content.](https://datatracker.ietf.org/doc/html/rfc7231)
- [RFC 7232: Hypertext Transfer Protocol (HTTP/1.1): Conditional Requests.](https://datatracker.ietf.org/doc/html/rfc7232)
- [RFC 7233: Hypertext Transfer Protocol (HTTP/1.1): Range Requests.](https://datatracker.ietf.org/doc/html/rfc7233)
- [RFC 7234: Hypertext Transfer Protocol (HTTP/1.1): Caching.](https://datatracker.ietf.org/doc/html/rfc7234)
- [RFC 7235: Hypertext Transfer Protocol (HTTP/1.1): Authentication.](https://datatracker.ietf.org/doc/html/rfc7235)
- [MDN Web Docs: HTTP overview and status code references.](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Status)
- [Beej's Guide to Network Programming (socket programming fundamentals).](https://beej.us/guide/bgnet/)

### AI Usage Disclosure
AI tools were used as an assistant for selective development support. Main usage:
- Refactoring support: help reorganize modules and improve readability in server runtime/event loop code.
- Debugging support: suggest hypotheses for parsing, routing, and edge-case failures.
- Test support: propose additional edge-case scenarios and verification ideas.
- Documentation redaction

All final architectural choices, implementation decisions, debugging validation, and code review were performed by project authors.
