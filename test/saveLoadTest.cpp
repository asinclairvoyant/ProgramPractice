#include "../calender.h"
#include <cassert>
#include <filesystem>
#include <iostream>
extern int idCount;
extern set<Event> events;
extern string EXE_DIR;
void loadInitTest() {
    load("testAccount");
    assert(idCount == 0);
    ifstream infile(string(EXE_DIR) + "/saving.txt");
    assert(infile.is_open());
}
void saveEmptyTest() {
    save("testAccount");
}
void saveTest() {
    EventTime start{ 1000y / 1 / 1, 1, 31 };
    EventTime rt{ 2000y / 1 / 1, 1, 31 };
    events.insert(Event{ 0, "Work", start, PRIORITY::HIGH, TYPE::ENTERTAINMENT, rt });
    idCount = 1;
    save("testAccount");
}
void loadTest() {
    load("testAccount");
    assert(events.size() == 3);
    for (const Event& e : events) {
        cout << e << '\n';
    }
}
// int main() {
//     loadTest();
// }
