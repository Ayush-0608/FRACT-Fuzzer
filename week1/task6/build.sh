#!/bin/bash
# Build one AFL++ binary per bug (run inside afl/, next to parser.cpp)
set -e; mkdir -p bin
for b in STACK UAF HEAP; do
  l=$(echo $b | tr A-Z a-z)
  AFL_USE_ASAN=1 afl-clang-fast++ -g -O1 -DBUG_$b parser.cpp -o bin/afl_$l
done
echo "built: $(ls bin)"