#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
using namespace std;
using Bytes = vector<uint8_t>;

constexpr size_t COV_SIZE = 1 << 10; //1KB of shared memory

class Runner {
    string path;
    string magic;
    int cov_fd;
    uint8_t* cov;
public:
    Runner(string target_path, string magic) : path(target_path), magic(magic) {
        //shared temp memory for coverage
        char tmpl[] = "/tmp/fract_cov_XXXXXX";
        cov_fd = mkstemp(tmpl);
        if (cov_fd < 0) throw runtime_error("could not create coverage file");
        unlink(tmpl);
        if (ftruncate(cov_fd, COV_SIZE) != 0) throw runtime_error("could not size coverage file");
        void* p = mmap(nullptr, COV_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, cov_fd, 0);
        if (p == MAP_FAILED) throw runtime_error("could not map coverage file");
        cov = static_cast<uint8_t*>(p);
        setenv("FUZZ_COV_FD", to_string(cov_fd).c_str(), 1);
    }
    ~Runner() { munmap(cov, COV_SIZE); close(cov_fd); }
    Runner(const Runner&) = delete;
    Runner& operator=(const Runner&) = delete;

    const uint8_t* coverage() const { return cov; }

    //returns true if the target crashed; coverage of this run is available through coverage()
    bool run(const Bytes& input) {
        memset(cov, 0, COV_SIZE);

        int fds[2];
        pipe(fds);

        //child
        pid_t pid = fork();
        if (pid == 0) {
            dup2(fds[0], STDIN_FILENO);
            close(fds[0]);
            close(fds[1]);

            int devnull = open("/dev/null", O_WRONLY);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            rlimit no_core{ 0, 0 };
            setrlimit(RLIMIT_CORE, &no_core);

            execl(path.c_str(), path.c_str(), magic.c_str(), (char*)nullptr);
            _exit(127);		//only reached if exec failed
        }

        //parent
        close(fds[0]);
        if (!input.empty()) write(fds[1], input.data(), input.size());
        close(fds[1]);

        int status = 0;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) == 127) throw runtime_error("could not start " + path);
        return WIFSIGNALED(status);
    }
};

struct FuzzResult {
    bool found = false;
    long long executions = 0;
    double time = 0;
    size_t corpus_size = 0;
    size_t edges = 0;
    Bytes input;
};

class Fuzzer {
    Runner& runner;
    Bytes seed;
    mt19937 rng;
    vector<Bytes> corpus;		//every input that ever reached a new edge
    vector<uint8_t> seen;		//edges reached so far, across all inputs

    int rand(int n) { return rng() % n; }

    void mutate(Bytes& b) {
        switch (rand(5)) {
        case 0:
            if (!b.empty()) b[rand(b.size())] ^= (1 << rand(8));
            break;
        case 1:
            if (!b.empty()) b[rand(b.size())] = rand(256);
            break;
        case 2:
            if (b.size() < 32) b.insert(b.begin() + rand(b.size() + 1), static_cast<unsigned char>(rand(256)));
            break;
        case 3:
            if (!b.empty()) b.erase(b.begin() + rand(b.size()));
            break;
        }
    }

    //update seen edges
    bool has_new_coverage() {
        const uint8_t* cov = runner.coverage();
        bool fresh = false;
        for (size_t i = 0; i < COV_SIZE; i++) {
            if (cov[i] && !seen[i]) {
                seen[i] = 1;
                fresh = true;
            }
        }
        return fresh;
    }

public:
    Fuzzer(Runner& runner, Bytes seed, unsigned rng_seed) : runner(runner), seed(seed), rng(rng_seed) {}

    FuzzResult fuzz(double timeout) {
        auto start = chrono::steady_clock::now();
        auto elapsed = [&] {
            return chrono::duration<double>(chrono::steady_clock::now() - start).count();
            };

        FuzzResult res;
        corpus = { seed };
        seen.assign(COV_SIZE, 0);

        //run seed
        res.executions++;
        if (runner.run(seed)) {
            res.found = true;
            res.input = seed;
        }
        has_new_coverage();

        while (!res.found && elapsed() < timeout) {
            Bytes candidate = corpus[rand(corpus.size())];
            mutate(candidate);
            res.executions++;
            if (runner.run(candidate)) {
                res.found = true;
                res.input = candidate;
                break;
            }
            if (has_new_coverage()) corpus.push_back(candidate);
        }
        res.time = elapsed();
        res.corpus_size = corpus.size();
        res.edges = count(seen.begin(), seen.end(), 1);
        return res;
    }
};

int main(int argc, char** argv) {
    if (argc < 2) {
        cerr << "usage: " << argv[0] << " <target> [magic=F] [timeout_seconds=30] [trials=5]\n";
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);		//handles pipe unread error

    string target = argv[1];
    string magic = (argc > 2) ? argv[2] : "F";
    double timeout = (argc > 3) ? stod(argv[3]) : 30.0;
    int trials = (argc > 4) ? stoi(argv[4]) : 5;

    Runner r(target, magic);
    Bytes seed = { 'A', 'A', 'A' };
    long double time = 0;
    long long executions = 0;

    for (int i = 0; i < trials; i++) {
        Fuzzer fuzzer(r, seed, 1000 + i);
        FuzzResult ans = fuzzer.fuzz(timeout);

        time += ans.time;
        executions += ans.executions;
        cout << "trial " << i + 1 << ": ";
        cout << ((ans.found) ? "FOUND in " : "NOT FOUND after ");
        cout << ans.time << " s (" << ans.executions << " executions, corpus " << ans.corpus_size << ", edges " << ans.edges << ")\n";
    }
    cout << "\nmean: " << time / ((trials > 0) ? trials : 1) << " s (" << executions / ((trials > 0) ? trials : 1) << " executions)\n";
}