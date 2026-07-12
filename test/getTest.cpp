#include "../calender.h"
#include <cassert>

void getDayTest() {
    load("testAccount");
    vector<Event> eod = getDay(10y / 1 / 1);
    for (const Event& e : eod) {
        e.beautifulPrint();
    }
}
void getTodayTest() {
    load("testAccount");
    vector<Event> eod = getToday();
    for (const Event& e : eod) {
        e.beautifulPrint();
    }
}
void getAllTest() {
    load("testAccount");
    vector<Event> es = getAll();
    for (const Event& e : es) {
        e.beautifulPrint();
    }
}
int main() {
    getAllTest();
    return 0;
}