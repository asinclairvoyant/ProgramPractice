#include "../calender.h"
#include <cassert>
#include <filesystem>
extern int idCount;
extern set<Event> events;
void loadInitTest() {
    load();
    assert(idCount == 0);
    ifstream infile(string(WORKSPACE_DIR) + "/saving.txt");
    assert(infile.is_open());
}
void saveEmptyTest() {
    save();
}
void saveTest() {
    EventTime start {1000y/1/1, 1, 31};
    EventTime rt {2000y/1/1, 1, 31};
    events.insert(Event{0, "Work", start, PRIORITY::HIGH, TYPE::ENTERTAINMENT, rt});
    idCount = 1;
    save();
}
void loadTest() {
    load();
    assert(events.size() == 3);
    for (const Event& e : events) {
        cout << e << '\n';
    }
}
// int main() {
//     loadTest();
// }
