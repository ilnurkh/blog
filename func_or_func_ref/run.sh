#!/usr/bin/env bash
set -ex -o pipefail
clang++ --gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13 -std=c++23 func_or_func_ref.cpp -o func_or_func_ref.exe -Wall -O2 -DNDEBUG
./func_or_func_ref.exe | tee report.txt
