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
    events.insert(Event{0, "1", start, PRIORITY::HIGH, TYPE::ENTERTAINMENT, rt});
    idCount = 1;
    save();
}
void loadTest() {
    load();
    assert(idCount == 2);
    assert(events.size() == 2);
    for (const Event& e : events) {
        cout << e << '\n';
    }
}
int main() {
    loadTest();
    return 0;
}
