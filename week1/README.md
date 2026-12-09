# Week 1 – Task 2: Simple Mutation Fuzzer

A basic mutation-based fuzzer and a target program that only "crashes" when it receives a specific magic string.

## Build

**Target**
```bash
clang++ -std=c++17 -O2 target.cpp -o target
```

**Fuzzer**
```bash
clang++ -std=c++17 -O2 simple_mutation.cpp -o simple_fuzzer
```

## Usage

### Run the target on its own
```bash
printf '' | ./target [magic=FUZZ]
printf '' | ./target -hex <magic_hex>
```

### Run the fuzzer
```bash
./simple_fuzzer <target> [magic=F] [timeout_seconds=30] [trials=5]
```

| Argument | Description | Default |
| -------- | ----------- | ------- |
| `target` | Path to the compiled target | required |
| `magic` | Magic string the fuzzer must discover | `F` |
| `timeout_seconds` | Max time per trial | `30` |
| `trials` | Number of independent runs | `5` |

**Examples**
```bash
./simple_fuzzer ./target F
./simple_fuzzer ./target FU 60 5
```

## Results

| Magic | Timeout (s) | Success | Mean time (s) | Mean executions |
| :---: | :---------: | :-----: | ------------: | --------------: |
| `F`   | 5           | 10/10   | 1.33          | 1,512           |
| `FU`  | 300         | 3/5     | 188.93        | 214,536         |
| `FUZ` | 300         | 0/3     | 300.00        | 324,815         |

## Observations

- Each extra magic byte makes the search much harder, because blind mutation has to guess every byte at once.
- `FUZ` never succeeded within 300 s, which motivates coverage-guided fuzzing.
