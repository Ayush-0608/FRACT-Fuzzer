# Task 6: AFL++

Fuzzing the same packet parser (`parser.cpp`) with three intentional memory-safety bugs using AFL++ and AddressSanitizer.

## Packet format

Same as Task 5

## Folder layout

```
afl/
  parser.cpp   target + AFL++ harness (main reads the input file)
  build.sh     builds the 3 fuzz targets
  run.sh       runs the experiments
  seeds/       initial corpus (valid packets)
```

## Setup

```bash
chmod +x build.sh run.sh
./build.sh
```

This creates `bin/afl_stack`, `bin/afl_uaf` and `bin/afl_heap`.

## Run

```bash
./run.sh [trials=5] [timeout_seconds=120]
```

## Output

| Path | Contents |
| ---- | -------- |
| `results.csv` | Time to crash for every trial (`TIMEOUT` if no crash was found) |
| `crashes/`    | Crash-inducing inputs |
| `work/`       | AFL++ output directory for each trial |

## Replay a crash

```bash
./bin/afl_stack crashes/<crash-file>
```

AddressSanitizer will print the bug type (`stack-buffer-overflow`, `heap-use-after-free` or `heap-buffer-overflow`) and the location in the code.

## Mean Time to Crash

UAF - 22.06s 
Heap Overflow - 4.57s 
Stack Overflow - 5.42s 