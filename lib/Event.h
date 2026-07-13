#ifndef EVENT_H
#define EVENT_H

#include <string>
#include <chrono>
#include <optional>
#include <tuple>
#include <compare>
#include <format>
#include <sstream>
#include <iomanip>

using namespace std;
using namespace chrono;
struct EventTime {
    year_month_day date;
    int hour;
    int minute;
    EventTime(year_month_day _date, int hour, int min) :
        date(_date), hour(hour), minute(min) {
    }

    auto operator<=>(const EventTime& other) const {
        return tie(date, hour, minute) <=> tie(other.date, other.hour, other.minute);
    }
    bool operator==(const EventTime& other) const = default;

    static EventTime now() {
        auto now_time_point = system_clock::now();
        auto local_time = current_zone()->to_local(now_time_point);
        auto local_day = floor<days>(local_time);
        hh_mm_ss time_of_day{ local_time - local_day };

        return EventTime{
            year_month_day{local_day},
            static_cast<int>(time_of_day.hours().count()),
            static_cast<int>(time_of_day.minutes().count())
        };
    }

    friend ostream& operator<<(ostream& os, const EventTime& evt);
};
inline ostream& operator<<(ostream& os, const EventTime& evt) {
    os << evt.date << " " << setfill('0') << setw(2)
        << evt.hour << ":" << setw(2) << evt.minute;
    return os;
}
template <typename T>
inline ostream& operator<<(ostream& os, const optional<T>& opt) {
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
inline const string PRIORITY_NAMES[] = { "Low", "Mid", "High" };
enum TYPE {
    STUDY, ENTERTAINMENT, LIFE
};
inline const string TYPE_NAMES[] = { "Study", "Entertainment", "Life" };

class Event {
public:
    int id;
    string name;
    EventTime start;
    PRIORITY priority;
    TYPE type;
    optional<EventTime> remindTime;

    Event(int _id, string _name, EventTime _start, PRIORITY pri = PRIORITY::MID,
        TYPE _type = TYPE::LIFE, optional<EventTime> rt = nullopt) : id(_id),
        name(_name), start(_start), priority(pri), type(_type), remindTime(rt) {
    }

    auto operator<=>(const Event& other) const {
        if (id == other.id) return id <=> other.id;
        return start <=> other.start;
    }
    bool operator==(const Event& other) const = default;

    string beautifulPrint() const {
        string pri = PRIORITY_NAMES[static_cast<int>(priority)];
        string typ = TYPE_NAMES[static_cast<int>(type)];
        stringstream ss;
        ss << format("ID:{:3}, Name:{:10}, Start Time:", id, name) << start
            << format(", Priority:{:4}, Type:{:13}, RemindTime:", pri, typ)
            << remindTime << '\n';
        return ss.str();
    }

    friend ostream& operator<<(ostream& os, const Event& e);
};
inline ostream& operator<<(ostream& os, const Event& e) {
    os << e.id << " " << e.name << " " << e.start << " " << e.priority << " "
        << e.type << " " << e.remindTime;
    return os;
}

#endif