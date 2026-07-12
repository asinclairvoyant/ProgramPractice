#include "../calender.h"
#include <cassert>
extern int idCount;
extern set<Event> events;
void addTest() {
    load("testAccount");
    int tmpCount = idCount;
    add("testAccount", "play", EventTime{ 10y / 1 / 1, 14, 10 }, PRIORITY::MID, TYPE::ENTERTAINMENT,
        EventTime(10y / 1 / 1, 14, 8));
    assert(tmpCount + 1 == idCount);
    save("testAccount");
}
void delTest() {
    load("testAccount");
    del("testAccount", 2);
    save("testAccount");
}
