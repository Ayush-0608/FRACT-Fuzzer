#include <iostream>
#include <cstring>
using namespace std;
int main() {
    char buf[1];
    strcpy(buf, "AA");//bug
    cout << buf << '\n';
    return 0;
}