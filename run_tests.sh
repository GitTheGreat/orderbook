#!/bin/sh
# Builds the order book and checks every tests/*.in against its tests/*.expected
g++ -std=c++17 -O2 -o orderbook main.cpp || exit 1
pass=0; fail=0
for input in tests/*.in; do
    expected="${input%.in}.expected"
    if ./orderbook < "$input" | diff -q - "$expected" > /dev/null; then
        echo "PASS $input"; pass=$((pass + 1))
    else
        echo "FAIL $input"; fail=$((fail + 1))
    fi
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
