#include <iostream>
#include <set>
#include <vector>
#include <fstream>
#include <ranges>
#include <string_view>
#include "lib/Event.h"

set<Event> events;
int idCount = -1;
void save() {
    ofstream outfile("saving.txt");
    if (!outfile.is_open()) {
        cerr << "Saving failed." << '\n';
        return;
    }
    outfile << idCount << '\n';
    for (const auto& e : events) {
        outfile << e << '\n';
    }
}
void load() {
    ifstream infile("saving.txt");
    if (!infile.is_open()) {
        cerr << "Loading failed." << '\n';
        return;
    }
    if (infile.peek() == ifstream::traits_type::eof()) {
        cout << "Initialize calender." << '\n';
        idCount = 0;
        return;
    }
    string line;
    getline(infile, line);
    idCount = stoi(line);
    while (getline(infile, line)) {
        auto unified_view = line | views::transform([](char c) {
            if (c == ':' || c == '-') return ' ';
            return c;
            });
        auto parts = unified_view | views::split(' ');
        vector<string> result;
        for (auto&& part : parts) {
            result.emplace_back(part.begin(), part.end());
        }
        if (result.size() != 10 && result.size() != 14) {
            cerr << "Data corrupted!" << '\n';
            return;
        }

        int id = stoi(result[0]);
        string name = result[1];
        chrono::year_month_day ymd = chrono::year(stoi(result[2])) / stoi(result[3])
            / stoi(result[4]);
        EventTime start{ ymd, stoi(result[5]), stoi(result[6]) };
        PRIORITY pri = static_cast<PRIORITY>(stoi(result[7]));
        TYPE type = static_cast<TYPE>(stoi(result[8]));
        optional<EventTime> remindTime;
        if (result.size() == 10) {
            remindTime = nullopt;
        } else {
            chrono::year_month_day rymd = chrono::year(stoi(result[9])) / stoi(result[10])
                / stoi(result[11]);
            remindTime = EventTime(rymd, stoi(result[12]), stoi(result[13]));
        }
        Event e{ name, start, pri, type, remindTime };
        events.insert(e);
    }
}
void testTimeStamp() {
    EventTime evt{ 2026y / 10 / 1, 6, 24 };
    EventTime e2{ 2026y / 10 / 1, 6, 24 };
    cout << (evt == e2) << '\n';

    cout << evt;
}
void testEventOutput() {
    EventTime evt{ 2026y / 10 / 1, 6, 24 };
    Event event{ "work", evt };
    cout << event;
}

int main() {


    return 0;
}






