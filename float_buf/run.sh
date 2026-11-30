set -x -e
clang++ -std=c++23 float_buf.cpp -o float_buf.exe -Wall -O2 -DNDEBUG 
LD_PRELOAD="/usr/lib/x86_64-linux-gnu/libtcmalloc_minimal.so.4" ./float_buf.exe | tee report_threaded.txt
