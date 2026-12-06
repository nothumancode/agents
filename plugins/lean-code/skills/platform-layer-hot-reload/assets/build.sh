#!/bin/sh
# build.sh - builds the platform executable and the application library.
# Usage: ./build.sh            build both
#        ./build.sh app        rebuild only the application library (safe while the platform runs)
#        APP_SPEED=60 ./build.sh app    rebuild with a changed constant to see hot reload
set -e

Compiler="${CC:-cc}"
Flags="-std=c11 -g -O1 -Wall -Wextra"
mkdir -p build

# Write to a temporary name and rename: the running platform never sees a half-written library.
$Compiler $Flags -shared -fPIC ${APP_SPEED:+-DAPP_SPEED=${APP_SPEED}.0f} app.c -o build/libapp.so.tmp
mv build/libapp.so.tmp build/libapp.so

if [ "$1" != "app" ]; then
    $Compiler $Flags -DAPP_INTERNAL=1 platform_posix.c -o build/platform -ldl
fi
