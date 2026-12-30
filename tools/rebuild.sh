#!/bin/bash
# tools/rebuild.sh : buildを作り直してビルドする
# 使い方: tools/rebuild.sh [Debug|Release]（省略すると Release） [-v]
set -e
cd "$(dirname "$0")/.."
TYPE=Release
VERBOSE=
for arg in "$@"; do
	case "$arg" in
	-v)	VERBOSE=--verbose ;;
	*)	TYPE=$arg ;;
	esac
done
rm -rf build
mkdir build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=$TYPE ..
cmake --build . $VERBOSE
