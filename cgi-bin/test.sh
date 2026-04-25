#!/bin/bash

HOST="localhost"
PORT="8080"

echo "=== TEST 1 : GET simple ==="
curl -v "http://$HOST:$PORT/cgi-bin/script.py"
echo ""

echo "=== TEST 2 : GET avec query string ==="
curl -v "http://$HOST:$PORT/cgi-bin/script.py?name=toto&age=42"
echo ""

echo "=== TEST 3 : POST avec body ==="
curl -v -X POST \
    -H "Content-Type: application/x-www-form-urlencoded" \
    -d "name=toto&age=42" \
    "http://$HOST:$PORT/cgi-bin/script.py"
echo ""

echo "=== TEST 4 : script inexistant (attendu 404) ==="
curl -v "http://$HOST:$PORT/cgi-bin/inexistant.py"
echo ""

echo "=== TEST 5 : hors cgi-bin (attendu fichier statique ou 404) ==="
curl -v "http://$HOST:$PORT/index.html"
echo ""
