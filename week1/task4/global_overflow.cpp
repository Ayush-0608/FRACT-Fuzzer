int table[10];
int main(int argc, char** argv) {
    (void)argv;
    table[10 + argc - 1] = 1;
    return 0;
}