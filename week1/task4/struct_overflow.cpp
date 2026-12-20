#include <iostream>
#include <cstring>
using namespace std;
struct User {
    char name[8];
    int id;
};
int main() {
    User* u = new User;
    u->id = 0;
    strcpy(u->name, "AAAAAAAAAAA");//bug
    cout << "id =" << u->id << '\n';
    delete u;
    return 0;
}