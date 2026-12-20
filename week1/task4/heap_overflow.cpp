int main() {
    int* a = new int[1];
    a[1] = 0;//bug
    delete[] a;
    return 0;
}