#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
# Only types/macros needed by the save-record header; no DS runtime is emulated.
cat > "$tmp/nds.h" <<'EOF'
#pragma once
#include <cstdint>
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
#define BIT(n) (1u << (n))
#define PACKED __attribute__((packed))
EOF
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$tmp" -Iarm9/source \
    tests/retail-loader.cpp -o "$tmp/test-retail-loader"
"$tmp/test-retail-loader"
