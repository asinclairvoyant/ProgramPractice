#include "calender.h"
#include <cstdint>
#include <map>
using namespace std;

/** A special hash function */
uint64_t fnv1a_64(const string& str) {
    uint64_t hash = 0xcbf29ce484222325ULL; // FNV offset basis
    for (char c : str) {
        hash ^= static_cast<uint8_t>(c);
        hash *= 0x100000001b3ULL;          // FNV prime
    }
    return hash;
}
/** Never try to reverse this LOL */
string hashhash(const string& password) {
    string salt = "7777777";
    string current_hash = password + salt;
    for (int i = 0; i < 10000; ++i) {
        size_t h = fnv1a_64(current_hash);
        current_hash = to_string(h);
    }
    return current_hash; 
}
map<string, string> users;

void loadUserData() {
    ifstream infile(string(WORKSPACE_DIR) + "/user.txt");
    if (!infile.is_open() || infile.peek() == char_traits<char>::eof()) {
        cout << "Initializing user data file." << '\n';
        ofstream outfile(string(WORKSPACE_DIR) + "/user.txt");
        if (!outfile.is_open()) {
            cerr << "User data file initialization failed!";
            return;
        }
        return; 
    }
    string line;
    while (getline(infile, line)) {
        if (line.empty()) continue;
        auto parts = line | views::split(' ');
        vector<string> result;
        for (auto&& part : parts) {
            result.emplace_back(part.begin(), part.end());
        }
        users[result[0]] = result[1];
    }
}
void saveUserData() {
    ofstream outfile(string(WORKSPACE_DIR) + "/user.txt");
    if (!outfile.is_open()) {
        cerr << "Saving user data failed." << '\n';
        return;
    }
    for (auto& [username, hash] : users) {
        outfile << username << " " << hash << '\n';
    }
}
void enterCalender(string username) {
    cout << "Welcome! " << username << ".\n";
}
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Too few arguments. Please run " << argv[0] << " -h for help.\n";
        return 0;
    }

    loadUserData();
    cout << "Please enter your user name (or create new one):";
    string username;
    cin >> username;
    string hash;
    if (!users.contains(username)) {
        cout << "Please set your password:";
        string pw;
        cin >> pw;
        hash = hashhash(pw);
        users[username] = hash;
        saveUserData();
        cout << "Entering new calender." << '\n';
        enterCalender(username);
        return 0;
    }
    cout << "Please enter password:";
    while (true) {
        string pw;
        cin >> pw;
        hash = hashhash(pw);
        if (hash == users[username]) {
            cout << "Entering calender." << '\n';
            enterCalender(username);
            return 0;
        } else {
            cout << "Wrong password. Please try again:";
        }
    }
    return 0;
}