#!/bin/sh
# Builds the plugin sources with clang, as build.sh does, and runs them under wine at shifted addresses.
set -e
cd "$(dirname "$0")/.."
out=build/recovery_test
rm -rf "$out"
mkdir -p "$out"
cp -r nvse compat.hpp src "$out"
find "$out/src" -type f -exec sed -i 's/0x0\([01]\)\([0-9A-F]\{6\}\)/0x2\1\2/g' {} +
includes=$(i686-w64-mingw32-g++ -E -x c++ -v - </dev/null 2>&1 | sed -n 's/^ \(.*\/c++.*\)$/-isystem \1/p')
sysroot="${MINGW_ROOT:-/usr/i686-w64-mingw32}"
compilers=
for file in tests/recovery.cpp $(find "$out/src" -name '*.cpp'); do
  "${CXX:-clang++}" --target=i686-w64-windows-gnu --sysroot="$sysroot" -std=c++20 -fms-extensions -O2 \
    -Wno-invalid-constexpr -fno-exceptions -fno-rtti -include compat.hpp $includes -isystem "$sysroot/include" \
    -I"$out" -I"$out/src" -c "$file" -o "$out/$(basename "$file" .cpp).o" &
  compilers="$compilers $!"
done
for compiler in $compilers; do wait "$compiler"; done
i686-w64-mingw32-g++ -static "$out"/*.o -o "$out/recovery_test.exe"
cd "$out"
WINEDEBUG=-all wine recovery_test.exe one-fix
WINEDEBUG=-all wine recovery_test.exe
