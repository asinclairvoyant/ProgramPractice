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

using namespace chrono;

void showNotification(const string& title, const string& message) {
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

            ofstream log_file(EXE_DIR + "/calendar_backend.log", ios::app);
            auto target_local_time = local_days{ ymd } + hours(hour) + minutes(min);
            auto target_sys_time = current_zone()->to_sys(target_local_time);

            log_file << "[TIMER] Remind time has been set to " << ymd << " " << hour << ":" << min << '\n';

            unique_lock<mutex> lock(mtx);
            bool was_cancelled = cv.wait_until(lock, target_sys_time, [this] {
                return cancelled;
                });

            if (was_cancelled) {
                log_file << "[TIMER] Reminder of event " << task_id << " has been cancelled.\n";
            } else {
                showNotification("Calender Remind", name);
            }
            });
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