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

int main(int argc, char** argv) {
    Bytes magic = from_hex(argc > 1 ? argv[1] : "46555a5a");

    //read bytes
    Bytes input((istreambuf_iterator<char>(cin)), istreambuf_iterator<char>());

    //starts with magic check
    int count = 0;
    while (count < magic.size() && count < input.size() && input[count] == magic[count]) count++;
    if (count == magic.size()) throw runtime_error("magic found");
    return count;
}