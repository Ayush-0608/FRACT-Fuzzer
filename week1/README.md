Task 2:

Compile the target :
    clang++ -std=c++17 -O2 target.cpp -o target

Run target independently: 
    printf '<input>' | ./target [magic=FUZZ]
    printf '<input>' | ./target -hex <magic-hex>

Compile the fuzzer :
    clang++ -std=c++17 -O2 simple_mutation.cpp -o simple_fuzzer

Run fuzzer :
    ./simple_fuzzer <target> [magic=F] [timeout_seconds=30] [trials=5]

Example:
    ./simple_fuzzer ./target F
    ./simple_fuzzer ./target FU 60 5

Trials:

| Magic | Timeout(s) | Success | Mean Time taken (s) | Mean Executions |
|-------|------------|---------|---------------------|-----------------|
| F     | 5          | 10/10   | 1.33441             | 1512            |
| FU    | 300        | 3/5     | 188.932             | 214536          |
| FUZ   | 300        | 0/3     | 300.001             | 324815          |
