#ifndef REMINDER_H
#define REMINDER_H

#include <chrono>
#include <cstdlib>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <thread>
#include <string>
#include <map>
#include "Logger.h"

using namespace chrono;

inline void showNotification(const string& title, const string& message) {
    LOG() << "[SYSTEM] Showing notification. Title: \"" << title << "\" Message: \"" << message << "\"\n";
    #ifdef _WIN32
    string cmd = "powershell -WindowStyle Hidden -Command \"Add-Type -AssemblyName PresentationFramework;[System.Windows.MessageBox]::Show('" + message + "', '" + title + "')\"";
    system(cmd.c_str());
    #elif __linux__
    string cmd = "notify-send '" + title + "' '" + message + "'";
    system(cmd.c_str());
    #endif
}

class ReminderTask {
private:
    mutex mtx;
    condition_variable cv;
    bool cancelled = false;
    thread worker;
    int task_id;
    string name;
public:
    ReminderTask(int id, string _name, year_month_day ymd, int hour, int min) :
        task_id(id), name(_name) {
        worker = thread([this, ymd, hour, min]() {
            auto target_local_time = local_days{ ymd } + hours(hour) + minutes(min);
            auto target_sys_time = current_zone()->to_sys(target_local_time);

            LOG() << "[TIMER] Remind time has been set to " << ymd << " " << setfill('0')
                << setw(2) << hour << ":" << setw(2) << min << '\n';

            unique_lock<mutex> lock(mtx);
            bool was_cancelled = cv.wait_until(lock, target_sys_time, [this] {
                return cancelled;
                });

            if (was_cancelled) {
                LOG() << "[TIMER] Reminder of event ID:" << task_id << " has been cancelled.\n";
            } else {
                showNotification("Calender Remind", name);
            }
            });
    }

    ReminderTask(int id, string _name, EventTime time) :
        ReminderTask(id, _name, time.date, time.hour, time.minute) {
    }


    ~ReminderTask() {
        cancel();
        if (worker.joinable()) {
            worker.join();
        }
    }

    void cancel() {
        {
            lock_guard<mutex> lock(mtx);
            cancelled = true;
        }
        cv.notify_one();
    }
};

#endif