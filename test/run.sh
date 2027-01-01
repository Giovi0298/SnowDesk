#!/bin/sh
# Prove del motore, senza Windows / engine tests, no Windows needed.
set -e
cd "$(dirname "$0")"; T=$(mktemp -d)
for t in cade monti seggiovia skilift parametri host cielo; do
  ${CXX:-g++} -O2 -std=c++17 -pthread $([ $t = cielo ] && echo -ffast-math) $t.cpp -o "$T/$t"
  "$T/$t" 2> "$T/$t.txt" > /dev/null || { cat "$T/$t.txt"; echo "FALLITA: $t"; exit 1; }
  cat "$T/$t.txt"
  grep -q "residui: nessuno" "$T/$t.txt"
done
grep -q "cadute 3 rialzati 3" "$T/cade.txt"
grep -q "colonne di montagna sopra le icone: 0," "$T/monti.txt"
if grep -h ERRORE "$T"/*.txt; then exit 1; fi
echo OK
