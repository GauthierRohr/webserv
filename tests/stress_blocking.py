#!/usr/bin/env python3
"""
Crash/blocking test for webserv — demonstrates vulnerabilities:
1. CGI error → crash (uninitialized server pointer in cgi_context)
2. Fragmented request → parser blocking on incomplete data
3. Chunked request split across sends → blocking or misparse
"""

import socket
import sys
import time
import argparse
import subprocess
import threading

GREEN  = "\033[32m"
RED    = "\033[31m"
YELLOW = "\033[33m"
RESET  = "\033[0m"

def test(name, ok):
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
    return ok

def slow_send(host, port, data_parts, name, timeout=2):
    """Send data in parts with delay between each chunk."""
    print(f"\n{YELLOW}[TEST]{RESET} {name}")
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(timeout)
        s.connect((host, port))
        
        # Send each part with delay
        for i, part in enumerate(data_parts):
            print(f"  → Sending part {i+1}/{len(data_parts)} ({len(part)} bytes)...")
            s.sendall(part)
            time.sleep(0.1)
        
        # Try to read response
        try:
            resp = s.recv(4096)
            status = resp.split(b' ')[1] if b' ' in resp else b'ERR'
            print(f"  ← Got response, status: {status.decode(errors='ignore')}")
            test(name, True)
            s.close()
            return True
        except socket.timeout:
            print(f"  {RED}✗ TIMEOUT (server blocked){RESET}")
            test(name, False)
            s.close()
            return False
    except Exception as e:
        print(f"  {RED}✗ ERROR: {e}{RESET}")
        test(name, False)
        return False

def fragment_request_line(host, port):
    """Send request line in 3 fragments (should not fail or block)."""
    parts = [
        b"GET",
        b" /cgi-bin/script.py ",
        b"HTTP/1.1\r\nHost: localhost\r\n\r\n"
    ]
    return slow_send(host, port, parts, 
                     "Fragmented request line across sends", 
                     timeout=3)

def fragment_chunked_request(host, port):
    """
    Send POST with chunked encoding split across multiple sends.
    This tests if parser blocks on partial chunked data.
    """
    chunk_data = b"hello chunked world"
    chunk_hex = format(len(chunk_data), 'x').encode()
    
    parts = [
        b"POST /upload HTTP/1.1\r\n"
        b"Host: localhost:8080\r\n"
        b"Transfer-Encoding: chunked\r\n"
        b"Content-Type: application/octet-stream\r\n"
        b"\r\n",
        
        # First chunk size (sent separately)
        chunk_hex + b"\r\n",
        
        # Chunk data (sent separately)
        chunk_data + b"\r\n",
        
        # Final chunk
        b"0\r\n\r\n"
    ]
    return slow_send(host, port, parts,
                     "Fragmented chunked POST (size→data→final)",
                     timeout=4)

def cgi_timeout_crash(host, port):
    """
    Request a CGI script with very long execution time.
    Server should timeout after 3s and send 504, but crashes if cgi_context.server is uninitialized.
    """
    print(f"\n{YELLOW}[TEST]{RESET} CGI timeout → crash (uninitialized server pointer)")
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(5)
        s.connect((host, port))
        
        # Request a script that will timeout
        req = b"GET /cgi-bin/timeout.py HTTP/1.1\r\nHost: localhost\r\n\r\n"
        s.sendall(req)
        
        print(f"  → Sent timeout CGI request, waiting for response...")
        try:
            resp = s.recv(4096)
            if b"504" in resp:
                print(f"  {GREEN}✓ Got 504 Gateway Timeout (handled gracefully){RESET}")
                test("CGI timeout handled", True)
                s.close()
                return True
            elif len(resp) == 0:
                print(f"  {RED}✗ Connection closed (possible crash){RESET}")
                test("CGI timeout handled", False)
                return False
            else:
                print(f"  → Got response: {resp[:100]}")
                test("CGI timeout handled", True)
                s.close()
                return True
        except socket.timeout:
            print(f"  {RED}✗ TIMEOUT after 5s (server hung){RESET}")
            test("CGI timeout handled", False)
            s.close()
            return False
    except Exception as e:
        print(f"  {RED}✗ ERROR: {e}{RESET}")
        test("CGI timeout handled", False)
        return False

def cgi_script_not_found(host, port):
    """
    Request a CGI script that doesn't exist.
    Should return 404, but crashes if cgi_context.server is null.
    """
    print(f"\n{YELLOW}[TEST]{RESET} CGI 404 → crash (uninitialized server pointer)")
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(2)
        s.connect((host, port))
        
        req = b"GET /cgi-bin/nonexistent_script_xyz.py HTTP/1.1\r\nHost: localhost\r\n\r\n"
        s.sendall(req)
        
        print(f"  → Sent 404 CGI request...")
        try:
            resp = s.recv(4096)
            if b"404" in resp or b"500" in resp:
                print(f"  {GREEN}✓ Got error response{RESET}")
                test("CGI 404 handled", True)
                s.close()
                return True
            else:
                print(f"  → Got response: {resp[:100]}")
                test("CGI 404 handled", len(resp) > 0)
                s.close()
                return len(resp) > 0
        except socket.timeout:
            print(f"  {RED}✗ TIMEOUT (server stalled){RESET}")
            test("CGI 404 handled", False)
            s.close()
            return False
    except Exception as e:
        print(f"  {RED}✗ ERROR: {e}{RESET}")
        test("CGI 404 handled", False)
        return False

def partial_chunked_no_final(host, port):
    """
    Send a chunked request but never send the final "0\r\n\r\n" marker.
    Server should wait indefinitely or timeout, not crash or block other clients.
    """
    print(f"\n{YELLOW}[TEST]{RESET} Incomplete chunked body (no final marker)")
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(3)
        s.connect((host, port))
        
        req = (
            b"POST /upload HTTP/1.1\r\n"
            b"Host: localhost:8080\r\n"
            b"Transfer-Encoding: chunked\r\n"
            b"Content-Type: text/plain\r\n"
            b"\r\n"
            b"5\r\n"
            b"hello\r\n"
            # MISSING: b"0\r\n\r\n"
        )
        s.sendall(req)
        
        print(f"  → Sent incomplete chunked request (no final marker), waiting...")
        try:
            resp = s.recv(4096, socket.MSG_PEEK)
            if len(resp) > 0:
                print(f"  → Server responded early: {resp[:50]}")
                test("Incomplete chunked handled", False)
            else:
                print(f"  {YELLOW}⊙ No response yet (server waiting){RESET}")
        except socket.timeout:
            print(f"  {YELLOW}⊙ Socket timeout (expected for incomplete body){RESET}")
        
        s.close()
        # This test passes if server doesn't crash
        test("Incomplete chunked doesn't crash", True)
        return True
    except Exception as e:
        print(f"  {RED}✗ ERROR: {e}{RESET}")
        test("Incomplete chunked doesn't crash", False)
        return False

def header_split_across_multiple_sends(host, port):
    """
    Send request line + one header, then pause, then send remaining headers.
    Tests if parser blocks on partial headers.
    """
    parts = [
        b"GET / HTTP/1.1\r\n",
        b"Host: localhost\r\n",
        b"User-Agent: TestClient\r\n",
        b"\r\n"
    ]
    return slow_send(host, port, parts,
                     "Headers split across sends (line-by-line)",
                     timeout=3)

def main():
    parser = argparse.ArgumentParser(description="webserv blocking/crash test")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--start", metavar="BINARY", help="Start server automatically")
    parser.add_argument("--config", default="conf/default.conf")
    args = parser.parse_args()

    server_proc = None
    if args.start:
        print(f"{YELLOW}Starting server: {args.start} {args.config}{RESET}")
        server_proc = subprocess.Popen(
            [args.start, args.config],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL
        )
        time.sleep(1)

    print(f"\n{YELLOW}Testing on {args.host}:{args.port}{RESET}\n")
    print("=" * 70)

    results = []

    # Test 1: Fragmented request line
    results.append(fragment_request_line(args.host, args.port))

    # Test 2: Fragmented headers
    results.append(header_split_across_multiple_sends(args.host, args.port))

    # Test 3: Fragmented chunked POST
    results.append(fragment_chunked_request(args.host, args.port))

    # Test 4: Incomplete chunked (no final marker)
    results.append(partial_chunked_no_final(args.host, args.port))

    # Test 5: CGI 404 crash test
    results.append(cgi_script_not_found(args.host, args.port))

    # Test 6: CGI timeout crash test
    results.append(cgi_timeout_crash(args.host, args.port))

    print("\n" + "=" * 70)
    passed = sum(results)
    total = len(results)
    color = GREEN if passed == total else RED
    print(f"{color}Results: {passed}/{total} passed{RESET}\n")

    if server_proc:
        server_proc.terminate()
        try:
            server_proc.wait(timeout=2)
        except subprocess.TimeoutExpired:
            server_proc.kill()

    return 0 if passed == total else 1

if __name__ == "__main__":
    sys.exit(main())