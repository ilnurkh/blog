set -x -e
clang++ -std=c++23 float_double_ops.cpp float_double_ops_tu2.cpp -o float_double_ops.exe -Wall -O2 -DNDEBUG
./float_double_ops.exe | tee report.txt
