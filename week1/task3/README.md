# Week 1 – Task 3: Coverage-Guided Mutation Fuzzer

A mutation-based fuzzer that keeps a corpus and uses edge coverage (SanitizerCoverage) as feedback, and a target program that only crashes when it receives a specific magic string.

## Build

**Target** (compiled with SanitizerCoverage)
```bash
clang++ -std=c++17 -O2 -fsanitize-coverage=trace-pc-guard target.cpp -o target
```

**Fuzzer**
```bash
clang++ -std=c++17 -O2 coverage_fuzzer.cpp -o coverage_fuzzer
```

## Usage

### Run the target on its own
```bash
printf 'FU' | ./target [magic=FUZZ]
```

### Run the fuzzer
```bash
./coverage_fuzzer <target> [magic=F] [timeout_seconds=30] [trials=5]
```

| Argument | Description | Default |
| -------- | ----------- | ------- |
| `target` | Path to the compiled target | required |
| `magic` | Magic string the fuzzer must discover (1–16 bytes) | `F` |
| `timeout_seconds` | Max time per trial | `30` |
| `trials` | Number of independent runs | `5` |

**Examples**
```bash
./coverage_fuzzer ./target F
./coverage_fuzzer ./target FUZZ 300 5
```

## Results

| Magic | Timeout (s) | Success | Mean time (s) | Mean executions | Mean Corpus size | Mean Edges |
| :---: | :---------: | :-----: | :-----------: | :-------------: | :--------------: | :--------: |
| `F`   | 5           | 5/5     | 2.66          | 2704            | 1                | 11         |
| `FU`  | 30          | 5/5     | 8.76          | 8638            | 2                | 13         |
| `FUZ` | 60          | 5/5     | 21.99         | 22148           | 5                | 17         |
| `FUZZ`| 100         | 5/5     | 31.21         | 29783           | 8                | 21         |