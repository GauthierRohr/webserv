#!/usr/bin/env python3
# CGI avec headers HTTP malformes

# Cas 1 : pas de ligne vide apres les headers (le serveur attend \r\n\r\n)
# print("Content-Type: text/html")
# <-- ligne vide manquante

# Cas 2 : header invalide (espace avant le nom)
print(" Content-Type: text/html")
print("X-Bad Header: valeur avec espace dans le nom")
print()  # ligne vide presente mais headers corrompus

print("<html><body>Bad headers CGI</body></html>")