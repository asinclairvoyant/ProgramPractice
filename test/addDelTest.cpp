#include "../calender.h"
#include <cassert>
extern int idCount;
extern set<Event> events;
void addTest() {
    load();
    int tmpCount = idCount;
    add("work", EventTime{1001y/1/1, 14, 29}, PRIORITY::MID, TYPE::LIFE);
    assert(tmpCount + 1 == idCount);
    save();
}
void delTest() {
    load();
    del(2);
    save();
}
int main() {
    delTest();
    return 0;
}