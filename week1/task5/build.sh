#!/bin/bash
# Build one libFuzzer binary per bug (run inside libfuzzer/, next to parser.cpp)
set -e; mkdir -p bin
for b in STACK UAF HEAP; do
  l=$(echo $b | tr A-Z a-z)
  clang++ -g -O1 -fsanitize=fuzzer,address -DBUG_$b parser.cpp -o bin/lf_$l
done
echo "built: $(ls bin)"