#!/bin/sh
# build.sh - the whole build. One compiler call per output. No build system, no dependency scanning.
# Usage: ./build.sh          builds debug and release into ./build
set -e

Compiler="${CXX:-c++}"
CommonFlags="-std=c++17 -g -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-parameter -Wno-missing-field-initializers -fno-exceptions -fno-rtti"

mkdir -p build

# Debug: no optimisation, internal tooling on, slow checks on.
$Compiler $CommonFlags -O0 -DAPP_INTERNAL=1 -DAPP_SLOW=1 code/app_main.cpp -o build/app_debug

# Release: optimised, internal tooling off, slow checks off.
$Compiler $CommonFlags -O2 -DAPP_INTERNAL=0 -DAPP_SLOW=0 code/app_main.cpp -o build/app_release
