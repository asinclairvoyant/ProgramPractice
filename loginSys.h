#ifndef LOGINSYS_H
#define LOGINSYS_H

#include "calender.h"
#include <iostream>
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
extern string EXE_DIR;
void loadUserData() {
    ifstream infile(EXE_DIR + "/user.txt");
    if (!infile.is_open() || infile.peek() == char_traits<char>::eof()) {
        cout << "Initializing user data file.\n";
        ofstream outfile(EXE_DIR + "/user.txt");
        if (!outfile.is_open()) {
            cerr << "User data file initialization failed!\n";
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
    ofstream outfile(EXE_DIR + "/user.txt");
    if (!outfile.is_open()) {
        cerr << "Saving user data failed.\n";
        return;
    }
    for (auto& [username, hash] : users) {
        outfile << username << " " << hash << '\n';
    }
}
string enterCalender(string username) {
    cout << "Welcome! " << username << ".\n";
    return username; // Back to main
}
string loginPage(string _username = "", string _password = "") {
    loadUserData();
    string username;
    if (_username == "") {
        cout << "Please enter your user name (or create new one):";
        cin >> username; // User make new line
    } else username = _username;
    string hash;
    // Create new user
    if (!users.contains(username)) {
        cout << "New account detected. Please set your password:";
        string pw;
        if (_password.empty()) {
            cin >> pw; // Interactive command-line registration.
        } else {
            pw = _password; // Non-interactive clients, such as the Qt GUI.
        }
        hash = hashhash(pw);
        users[username] = hash;
        saveUserData();
        cout << "Account set up successfully.\n";
        enterCalender(username);
        return username;
    }

    if (_password == "") {
        cout << "Please enter password:";
        while (true) {
            string pw;
            cin >> pw;
            hash = hashhash(pw);
            if (hash == users[username]) {
                enterCalender(username);
                return username;
            } else {
                cout << "Wrong password. Please try again:";
            }
        }
    } else {
        hash = hashhash(_password);
        if (hash == users[username]) {
            enterCalender(username);
            return username;
        } else {
            cout << "Wrong password. Command failed.\n";
            exit(1);
        }
    }
    return "";
}

#endif
