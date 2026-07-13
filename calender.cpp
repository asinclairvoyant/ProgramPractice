#include "calender.h"
#include "lib/Logger.h"
#include "lib/Reminder.h"
#include <algorithm>
#include <iostream>


int idCount = -1;
set<Event> events;
string EXE_DIR;
void save(string username) {
    ofstream outfile(EXE_DIR + "/" + username + "_saving.txt");
    if (!outfile.is_open()) {
        LOG() << "[SERVER] Cannot open saving file of user: "<< username << '\n';
        return;
    }
    outfile << idCount << '\n';
    for (const auto& e : events) {
        outfile << e << '\n';
    }
}

void load(string username) {
    map<int, unique_ptr<ReminderTask>> emptyMap;
    load(username, emptyMap);
}
/** Called by server when it's still at front end */
void load(string username, map<int, unique_ptr<ReminderTask>>& timer_manager) {
    ifstream infile(EXE_DIR + "/" + username + "_saving.txt");
    if (!infile.is_open() || infile.peek() == char_traits<char>::eof()) {
        
        ofstream outfile(EXE_DIR + "/" + username + "_saving.txt");
        if (!outfile.is_open()) {
            cerr << "File initialization failed!\n";
            return;
        }
        idCount = 0;
        save(username);
        cout << "New calender set up successfully.\n";
        return;
    }
    string line;
    getline(infile, line);
    idCount = stoi(line);
    while (getline(infile, line)) {
        if (line.empty()) continue;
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
            cerr << "Data corrupted! Line size: " << result.size() << '\n';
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
        } else if (result.size() == 14) {
            chrono::year_month_day rymd = chrono::year(stoi(result[9])) / stoi(result[10])
                / stoi(result[11]);
            remindTime = EventTime(rymd, stoi(result[12]), stoi(result[13]));
            if (remindTime <= EventTime::now()) {
                LOG() << "[TIMER] WARNING: Desired remind time has passed.\n";
            } else {
                timer_manager[id] = make_unique<ReminderTask>(id, name, rymd,
                    stoi(result[12]), stoi(result[13]));
            }
        }
        Event e{ id, name, start, pri, type, remindTime };

        events.insert(e);
    }
}

pair<bool, int> add(string username, string name, EventTime start, PRIORITY pri, TYPE type,
    optional<EventTime> rt) {
    auto [it, inserted] = events.insert(Event{ idCount++, name, start, pri, type, rt });
    if (!inserted) {
        LOG() << "[SERVER] Event adding failed. Desired start time is occupied." << '\n';
        return { false, -1 };
    }
    save(username);
    return { true, idCount - 1 };
}

/** Return false if no match. */
bool del(string username, int id) {
    auto it = find_if(events.begin(), events.end(), [id](Event e) {
        return e.id == id;
        });
    if (it == events.end()) return false;
    events.erase(*it);
    save(username);
    return true;
}

vector<Event> getToday() {
    auto now = chrono::system_clock::now();
    auto current_floor = chrono::floor<chrono::days>(now);
    chrono::year_month_day ymd{ current_floor };
    return getDay(ymd);
}

/** Using defensive copying */
vector<Event> getAll() {
    vector<Event> defensiveCopy;
    for (const Event& e : events) {
        defensiveCopy.push_back(e);
    }
    return defensiveCopy;
}

/** Should be called after `load()` */
vector<Event> getDay(chrono::year_month_day ymd) {
    vector<Event> result;
    for (const Event& e : events) {
        if (e.start.date == ymd) {
            result.push_back(e);
        }
    }
    return result;
}





