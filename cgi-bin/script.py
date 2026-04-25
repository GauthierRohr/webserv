#!/usr/bin/env python3
import os
import sys

method = os.environ.get("REQUEST_METHOD", "GET")
query  = os.environ.get("QUERY_STRING", "")

if method == "POST":
    length = int(os.environ.get("CONTENT_LENGTH", 0))
    body   = sys.stdin.read(length) if length > 0 else ""
else:
    body = ""

html = "<!DOCTYPE html><html><body><h1>CGI OK</h1><p>Method: " + method + "</p><p>Query: " + (query or "(vide)") + "</p><p>Body: " + (body or "(vide)") + "</p></body></html>"

sys.stdout.write("Content-Type: text/html\r\n")
sys.stdout.write("Content-Length: " + str(len(html)) + "\r\n")
sys.stdout.write("\r\n")
sys.stdout.write(html)
sys.stdout.flush()
