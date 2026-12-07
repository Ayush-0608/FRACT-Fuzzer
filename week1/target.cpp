#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
using Bytes = vector<unsigned char>;

//to be able to type in all magic sequences as argument
Bytes from_hex(const string& s) {
    Bytes ans;
    for (int i = 0; i + 1 < s.size(); i += 2) {
        ans.push_back(static_cast<unsigned char>(stoi(s.substr(i, 2), nullptr, 16)));
    }
    return ans;
}

Bytes from_string(const string& s) {
    return Bytes(s.begin(), s.end());
}

int main(int argc, char** argv) {
    //get magic as argument
    Bytes magic;
    if (argc > 2 && string(argv[1]) == "-hex") magic = from_hex(argv[2]);
    else magic = from_string((argc > 1) ? argv[1] : "FUZZ");

    //read bytes
    Bytes input((istreambuf_iterator<char>(cin)), istreambuf_iterator<char>());

    //starts with magic check
    int count = 0;
    while (count < magic.size() && count < input.size() && input[count] == magic[count]) count++;
    if (count == magic.size()) throw runtime_error("magic found");
    return count;
}