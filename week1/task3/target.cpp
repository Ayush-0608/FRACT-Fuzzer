#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>
using namespace std;

constexpr size_t COV_SIZE = 1 << 10;
static uint8_t* cov_map = nullptr;

extern "C" __attribute__((no_sanitize("coverage")))
void __sanitizer_cov_trace_pc_guard_init(uint32_t* start, uint32_t* stop) {
    static uint32_t next_id = 0;
    if (start == stop || *start) return;
    for (uint32_t* g = start; g < stop; g++) *g = ++next_id;

    const char* fd = getenv("FUZZ_COV_FD");
    if (fd && !cov_map) {
        void* p = mmap(nullptr, COV_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, atoi(fd), 0);
        if (p != MAP_FAILED) cov_map = static_cast<uint8_t*>(p);
    }
}

extern "C" __attribute__((no_sanitize("coverage")))
void __sanitizer_cov_trace_pc_guard(uint32_t* guard) {
    if (cov_map && *guard < COV_SIZE) cov_map[*guard] = 1;
}

//prevent compiler form merging seqchecks
static volatile int g_prevent_merge = 0;

#define SEQ_CHECK(i) do {\
        if (s_m <= (i)) {\
            if (depth_out) *depth_out = i;\
            return true;\
        }\
        if (s_i <= static_cast<size_t>(i) || input[i] != magic[i]) {\
            if (depth_out) *depth_out = i;\
            return false;\
        }\
        g_prevent_merge = i + 1;\
    } while (false)

bool check_sequential_target(uint8_t* input, size_t s_i, string& magic, size_t s_m, int* depth_out) {
    if (s_m <= 0) {
        if (depth_out) *depth_out = 0;
        return false;
    }

    SEQ_CHECK(0);
    SEQ_CHECK(1);
    SEQ_CHECK(2);
    SEQ_CHECK(3);
    SEQ_CHECK(4);
    SEQ_CHECK(5);
    SEQ_CHECK(6);
    SEQ_CHECK(7);
    SEQ_CHECK(8);
    SEQ_CHECK(9);
    SEQ_CHECK(10);
    SEQ_CHECK(11);
    SEQ_CHECK(12);
    SEQ_CHECK(13);
    SEQ_CHECK(14);
    SEQ_CHECK(15);

    if (depth_out) *depth_out = 16;
    return true;
}

int main(int argc, char** argv) {
    string magic = (argc > 1) ? argv[1] : "FUZZ";
    if (magic.empty() || magic.size() > 16) {
        cerr << "magic must be 1-16 bytes\n";
        return 2;
    }

    uint8_t buf[64];
    size_t n, s = 0;
    while (s < sizeof(buf) && (n = read(STDIN_FILENO, buf + s, sizeof(buf) - s)) > 0) s += n;

    int depth = 0;
    bool found = check_sequential_target(buf, s, magic, magic.size(), &depth);
    // cerr << "depth " << depth << "/" << magic.size() << "\n";

    if (found) throw runtime_error("magic found");
    return 0;
}