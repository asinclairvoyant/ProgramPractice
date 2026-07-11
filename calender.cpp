#include <iostream>
#include <string>
#include <chrono>
#include <optional>
#include <fstream>
using namespace std;
struct EventTime {
    chrono::year_month_day date;
    chrono::hours hours;
    chrono::minutes minutes;
    EventTime(chrono::year_month_day _date, int hour, int min) :
        date(_date), hours(hour), minutes(min) {
    }
    bool operator== (const EventTime& other) const {
        return (date == other.date) && (hours == other.hours) && (minutes == other.minutes);
    }

};
enum PRIORITY {
    LOW, MID, HIGH
};
enum TYPE {
    STUDY, ENTERTAINMENT, LIFE
};
class Event {
private:
    int id;

public:
    string name;
    EventTime start;
    PRIORITY priority;
    TYPE type;
    optional<EventTime> remindTime;

    Event(string _name, EventTime _start, PRIORITY pri = PRIORITY::MID,
         TYPE _type = TYPE::LIFE, optional<EventTime> rt = nullopt) : 
        name(_name), start(_start), priority(pri), type(_type), remindTime(rt) {}
};

int save() {
    ofstream outfile("saving.txt");
    if (!outfile.is_open()) {
        cerr << "无法打开文件进行写入！" << endl;
        return 1;
    }
    // for (int i = 0; i < )
}
void load() {

}
void testTimeStamp() {
    EventTime event{ 2026y / 10 / 1, 6, 24 };
    EventTime e2{ 2026y / 10 / 1, 6, 24 };
    cout << (event == e2);

    // cout << event.date << " " << event.hours.count() << ":" << event.minutes.count();
}
int main() {
    testTimeStamp();
    return 0;
}