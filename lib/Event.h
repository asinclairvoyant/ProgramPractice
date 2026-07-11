#ifndef EVENT_H
#define EVENT_H

#include <string>
#include <chrono>
#include <optional>
#include <tuple>
#include <compare>

using namespace std;

struct EventTime {
    chrono::year_month_day date;
    chrono::hours hours;
    chrono::minutes minutes;
    EventTime(chrono::year_month_day _date, int hour, int min) :
        date(_date), hours(hour), minutes(min) {
    }
    bool operator==(const EventTime& other) const {
        return tie(date, hours, minutes) == tie(other.date, other.hours, other.minutes);
    }
    auto operator<=> (const EventTime& other) const {
        return tie(date, hours, minutes) <=> tie(other.date, other.hours, other.minutes);
    }

    friend ostream& operator<<(ostream& os, const EventTime& evt);
};
ostream& operator<<(ostream& os, const EventTime& evt) {
    os << evt.date << " " << evt.hours.count() << ":" << evt.minutes.count();
    return os;
}
template <typename T>
ostream& operator<<(ostream& os, const optional<T>& opt) {
    if (opt.has_value()) {
        os << *opt;
    } else {
        os << "Null";
    }
    return os;
}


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
        name(_name), start(_start), priority(pri), type(_type), remindTime(rt) {
    }

    friend void save();
    friend void testEventOutput();
    friend ostream& operator<<(ostream& os, const Event& e);
};
ostream& operator<<(ostream& os, const Event& e) {
    os << e.id << " " << e.name << " " << e.start << " " << e.priority << " "
        << e.type << " " << e.remindTime << '\n';
    return os;
}

#endif