#ifndef CALENDER_H
#define CALENDER_H  

#include <iostream>
#include <set>
#include <vector>
#include <fstream>
#include <ranges>
#include <string_view>
#include "lib/Event.h"

void save();
void load();
void del(int id);
void add(string name, EventTime start, PRIORITY pri = PRIORITY::MID,
        TYPE type = TYPE::LIFE, optional<EventTime> rt = nullopt);
#endif

