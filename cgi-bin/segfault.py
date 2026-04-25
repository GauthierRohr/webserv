#!/usr/bin/env python3
# CGI qui provoque un segfault via ctypes
import ctypes

print("Content-Type: text/html")
print()

# Dereference un pointeur null -> SIGSEGV
ctypes.string_at(0)