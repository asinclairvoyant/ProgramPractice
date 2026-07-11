#include "../calender.h"
#include <cassert>
extern int idCount;
extern set<Event> events;
void getDayTest(){
    load();
    vector<Event> eod = getDay(10y/1/1);
    for (const Event& e : eod) {
        e.beautifulPrint();
    }
    
}
int main() {
    getDayTest();
    return 0;
}