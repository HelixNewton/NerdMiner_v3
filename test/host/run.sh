#!/bin/sh
# Builds and runs the PC-side tests. Needs g++ and the OpenSSL
# headers (Debian/Ubuntu: apt install g++ libssl-dev).
set -e
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra -fsanitize=address,undefined -Itest/host -Isrc \
    test/host/test_main.cpp src/webSecurity.cpp -lcrypto -o "$out/tests"
"$out/tests"
