#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <sys/resource.h>
#include <sys/wait.h>	
#include <unistd.h>
#include <vector>
using namespace std;
using Bytes = vector<unsigned char>;

class Runner {
	string path;
	string magic;
public:
	Runner(string target_path, string magic) : path(target_path), magic(magic) {}

	bool run(const Bytes& input) {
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
	Bytes input;
};

class Fuzzer {
	Runner& runner;
	Bytes seed;
	mt19937 rng;

	int rand(int n) { return rng() % n; }

	void mutate(Bytes& b) {
		switch (rand(4)) {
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

public:
	Fuzzer(Runner& runner, Bytes seed, unsigned rng_seed) : runner(runner), seed(seed), rng(rng_seed) {}

	FuzzResult fuzz(double timeout) {
		auto start = chrono::steady_clock::now();
		auto elapsed = [&] {
			return chrono::duration<double>(chrono::steady_clock::now() - start).count();
			};

		FuzzResult res;
		while (elapsed() < timeout) {
			mutate(seed);
			res.executions++;
			if (runner.run(seed)) {
				res.found = true;
				res.input = seed;
				break;
			}
		}
		res.time = elapsed();
		return res;
	}
};

int main(int argc, char** argv) {
	if (argc < 2) {
		cerr << "Not enough arguments";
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
		cout << ans.time << " s (" << ans.executions << " executions)\n";
	}
	cout << "\nmean: " << time / ((trials > 0) ? trials : 1) << " s (" << executions / ((trials > 0) ? trials : 1) << " executions)\n";
}