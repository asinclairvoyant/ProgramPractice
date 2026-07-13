#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <mutex>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>

using namespace std;

class SafeLogger {
private:
    ofstream file;
    mutex mtx;
public:
    SafeLogger() {

    }

    SafeLogger(const string& filename) {
        file.open(filename, ios::app);
        if (!file.is_open()) {
            cerr << "[SYSTEM] ERROR: Cannot open log file.\n";// We don't know where this will go
        }
    }

    bool setFilename(const string& filename) {
        file.open(filename, ios::app);
        if (!file.is_open()) {
            cerr << "[SYSTEM] ERROR: Cannot open log file.\n";// We don't know where this will go
            return false;
        }
        return true;
    }

    ~SafeLogger() {
        if (file.is_open()) {
            file.close();
        }
    }

    void write(const string& message) {
        lock_guard<mutex> lock(mtx);

        if (file.is_open()) {
            time_t t = time(nullptr);
            tm* now = localtime(&t);
            file << put_time(now, "%Y-%m-%d %H:%M:%S ") << message;
            file.flush();
        }
    }
};

class LogStream {
private:
    SafeLogger& logger;
    ostringstream oss;

public:
    LogStream(SafeLogger& logger) : logger(logger) {}

    template <typename T>
    LogStream& operator<<(const T& data) {
        oss << data;
        return *this;
    }

    ~LogStream() {
        logger.write(oss.str());
    }
};

inline SafeLogger logger;
#define LOG() LogStream(logger)

#endif