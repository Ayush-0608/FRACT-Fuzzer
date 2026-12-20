/*
Packet: ['P'] [type] [len] [payload...]
type 'S' -> stack buffer overflow   (build with -DBUG_STACK)
type 'U' -> use-after-free          (build with -DBUG_UAF)
type 'H' -> heap buffer overflow    (build with -DBUG_HEAP)
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile int sink;
struct msg { int code; char name[12]; };

static void handle_stack(const uint8_t* p, size_t len) {
    char b[10];
#ifdef BUG_STACK
    memcpy(b, p, len);//stack overflow
#else
    memcpy(b, p, len < 10 ? len : 10);
#endif
    sink += b[0];
}

static void handle_uaf(const uint8_t* p, size_t len) {
    struct msg* m = (struct msg*)malloc(sizeof * m);
    m->code = len ? p[0] : 0;
#ifdef BUG_UAF
    if (len && p[0] == 'X') free(m);
#endif
    sink += m->code;//use after free
#ifdef BUG_UAF
    if (!(len && p[0] == 'X')) free(m);
#else
    free(m);
#endif
}

static void handle_heap(const uint8_t* p, size_t len) {
    char* b = (char*)malloc(10);
#ifdef BUG_HEAP
    memcpy(b, p, len);//heap overflow
#else
    memcpy(b, p, len < 10 ? len : 10);
#endif
    sink += b[0];
    free(b);
}

int parse_packet(const uint8_t* d, size_t n) {
    if (n < 3 || d[0] != 'P') return -1;
    uint8_t type = d[1], len = d[2];
    const uint8_t* payload = d + 3;
    size_t avail = n - 3;
    if (len > avail) len = (uint8_t)avail;
    switch (type) {
    case 'S': handle_stack(payload, len); break;
    case 'U': handle_uaf(payload, len);   break;
    case 'H': handle_heap(payload, len);  break;
    default:  return -1;
    }
    return 0;
}

int main(int argc, char** argv) {
    static uint8_t buf[4096];
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : stdin;
    if (!f) return 1;
    size_t n = fread(buf, 1, sizeof buf, f);
    parse_packet(buf, n);
    return 0;
}