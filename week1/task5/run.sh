#!/bin/bash
# usage: ./run.sh [trials=5] [timeout_sec=120]
TRIALS=${1:-5}; TMO=${2:-120}
mkdir -p crashes work
echo "fuzzer,bug,trial,seconds" > results.csv
export ASAN_OPTIONS=abort_on_error=1:symbolize=0:detect_leaks=0
for bug in stack uaf heap; do
  for t in $(seq 1 $TRIALS); do
    rm -rf work/$bug; mkdir -p work/$bug; cp seeds/* work/$bug/
    s=$(date +%s.%N)
    { timeout $TMO bin/lf_$bug -max_total_time=$TMO -seed=$t \
        -artifact_prefix=crashes/${bug}_${t}_ work/$bug >/dev/null 2>&1; } 2>/dev/null
    rc=$?; e=$(date +%s.%N)
    if [ $rc -ne 0 ] && [ $rc -ne 124 ]; then r=$(echo "$e - $s" | bc); else r=TIMEOUT; fi
    echo "libfuzzer,$bug,$t,$r" | tee -a results.csv
  done
done
echo; echo "== mean time to crash =="
awk -F, 'NR>1{t[$2]++} NR>1&&$4!="TIMEOUT"{s[$2]+=$4;n[$2]++}
 END{for(k in t) printf "%-6s %.2fs (%d/%d found)\n",k,(n[k]?s[k]/n[k]:0),n[k],t[k]}' results.csv