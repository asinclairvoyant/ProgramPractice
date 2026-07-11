#include "../calender.h"
#include <cassert>
extern int idCount;
void getDayTest(){
    load();
    vector<Event> eod = getDay(10y/1/1);
    for (const Event& e : eod) {
        e.beautifulPrint();
    }
}
void getTodayTest(){
    load();
    vector<Event> eod = getToday();
    for (const Event& e : eod) {
        e.beautifulPrint();
    }
}
void getAllTest(){
    load();
    vector<Event> es = getAll();
    for (const Event& e : es) {
        e.beautifulPrint();
    }
}
int main() {
    getAllTest();
    return 0;
}