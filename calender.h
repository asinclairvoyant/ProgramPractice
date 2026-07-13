#ifndef CALENDER_H
#define CALENDER_H  

#include <set>
#include <vector>
#include <fstream>
#include <ranges>
#include <string_view>
#include <utility>
#include "lib/Event.h"
#include "lib/Reminder.h"

void save(string username);
void load(string username, map<int, unique_ptr<ReminderTask>>& timer_manager);
void load(string username);
bool del(string username, int id);
pair<bool, int> add(string username, string name, EventTime start, PRIORITY pri = PRIORITY::MID,
        TYPE type = TYPE::LIFE, optional<EventTime> rt = nullopt);
vector<Event> getDay(chrono::year_month_day ymd);
vector<Event> getToday();
vector<Event> getAll();

#endif

