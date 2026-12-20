#!/bin/bash
# usage: ./run.sh [trials=5] [timeout_sec=120]
TRIALS=${1:-5}; TMO=${2:-120}
mkdir -p crashes work
echo "fuzzer,bug,trial,seconds" > results.csv
export ASAN_OPTIONS=abort_on_error=1:symbolize=0:detect_leaks=0
export AFL_SKIP_CPUFAIL=1 AFL_NO_UI=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
for bug in stack uaf heap; do
  for t in $(seq 1 $TRIALS); do
    out=work/${bug}_$t; rm -rf $out
    s=$(date +%s.%N)
    afl-fuzz -i seeds -o $out -m none -s $t -- bin/afl_$bug @@ >/dev/null 2>&1 &
    pid=$!; r=TIMEOUT
    while [ "$(echo "$(date +%s.%N) - $s < $TMO" | bc)" = 1 ]; do
      if ls $out/default/crashes/id:* >/dev/null 2>&1; then
        r=$(echo "$(date +%s.%N) - $s" | bc); break
      fi
      sleep 0.2
    done
    kill $pid 2>/dev/null; wait $pid 2>/dev/null
    for f in $out/default/crashes/id:*; do
      [ -f "$f" ] && cp "$f" "crashes/${bug}_${t}_$(basename "$f" | tr ':,' '__')"
    done
    echo "afl++,$bug,$t,$r" | tee -a results.csv
  done
done
echo; echo "== mean time to crash =="
awk -F, 'NR>1{t[$2]++} NR>1&&$4!="TIMEOUT"{s[$2]+=$4;n[$2]++}
 END{for(k in t) printf "%-6s %.2fs (%d/%d found)\n",k,(n[k]?s[k]/n[k]:0),n[k],t[k]}' results.csv