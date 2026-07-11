#include "../calender.h"
#include <cassert>
extern int idCount;
extern set<Event> events;
void addTest() {
    load();
    int tmpCount = idCount;
    add("play", EventTime{10y/1/1, 14, 10}, PRIORITY::MID, TYPE::ENTERTAINMENT,
        EventTime(10y/1/1, 14, 8));
    assert(tmpCount + 1 == idCount);
    save();
}
void delTest() {
    load();
    del(2);
    save();
}
