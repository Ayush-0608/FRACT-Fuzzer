#include <iostream>
using namespace std;
int main() {
    int* p = new int[4];
    p[0] = 10;
    delete[] p;
    cout << p[0] << '\n';//bug
    return 0;
}