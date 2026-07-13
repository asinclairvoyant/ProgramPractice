#include "../calender.h"
#include <cassert>
void testTimeStamp() {
    EventTime evt{ 2026y / 10 / 1, 6, 24 };
    EventTime e2{ 2026y / 10 / 1, 6, 24 };
    cout << (evt == e2) << '\n';
    cout << evt;
}
void testEventOutput() {
    EventTime evt{ 2026y / 10 / 1, 6, 24 };
    Event event{ 0, "work", evt };
    cout << event;
}