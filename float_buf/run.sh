#!/usr/bin/env bash
set -ex -o pipefail
clang++ --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13 -std=c++23 float_buf.cpp -o float_buf.exe -Wall -O2 -DNDEBUG
./float_buf.exe "$@" | tee report_threaded.txt
