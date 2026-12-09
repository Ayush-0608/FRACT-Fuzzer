#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
using Bytes = vector<unsigned char>;

//to handle a;; magic variants
Bytes from_hex(const string& s) {
    Bytes ans;
    for (size_t i = 0; i + 1 < s.size(); i += 2) {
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

    Bytes input((istreambuf_iterator<char>(cin)), istreambuf_iterator<char>());
    size_t count = 0, index = 0;
    while (index < magic.size() && index < input.size()) {
        if (input[index] == magic[index]) count++;
        index++;
    }
    if (count == magic.size()) throw runtime_error("magic found");
    return count;
}