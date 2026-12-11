// Starter for the Fulmis assessment. Reads one command per line and prints one line per command.
// Build: g++ -O2 -std=c++17 -o solution starter.cpp
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        istringstream in(line);
        string cmd;
        in >> cmd;
        if (cmd == "INIT") {
            long long blocks, blockSize; in >> blocks >> blockSize;
            cout << "ok" << '\n';
        } else if (cmd == "ADD") {
            string id; long long p, m; in >> id >> p >> m;
            cout << "TODO" << '\n';
        } else if (cmd == "STEP") {
            cout << "TODO" << '\n';
        } else {
            cout << "TODO" << '\n';
        }
    }
}
