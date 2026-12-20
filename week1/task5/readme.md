# Task 5: libFuzzer

Fuzzing a small packet parser (`parser.cpp`) with three intentional memory-safety bugs using libFuzzer and AddressSanitizer.

## Packet format

```
['P'] [type] [len] [payload...]
```

| Type | Bug | Build flag |
| :--: | --- | ---------- |
| `S`  | Stack buffer overflow | `-DBUG_STACK` |
| `U`  | Use-after-free        | `-DBUG_UAF`   |
| `H`  | Heap buffer overflow  | `-DBUG_HEAP`  |

Each bug is compiled into its own binary so it can be tested independently.

## Folder layout

```
libfuzzer/
  parser.cpp   target + libFuzzer harness
  build.sh     builds the 3 fuzzers
  run.sh       runs the experiments
  seeds/       initial corpus (valid packets)
```

## Setup

```bash
chmod +x build.sh run.sh
./build.sh
```

This creates `bin/lf_stack`, `bin/lf_uaf` and `bin/lf_heap`.

## Run

```bash
./run.sh [trials=5] [timeout_seconds=120]
```

## Output

| Path | Contents |
| ---- | -------- |
| `results.csv` | Time to crash for every trial (`TIMEOUT` if no crash was found) |
| `crashes/`    | Crash-inducing inputs |
| `work/`       | Working corpus for each trial |

## Replay a crash

```bash
./bin/lf_stack crashes/<crash-file>
```

AddressSanitizer will print the bug type (`stack-buffer-overflow`, `heap-use-after-free` or `heap-buffer-overflow`) and the location in the code.

## Mean Time to Crash

UAF - 0.04s 
Heap Overflow - 0.02s 
Stack Overflow - 0.03s 