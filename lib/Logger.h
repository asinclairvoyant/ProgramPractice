#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <mutex>
#include <string>

class SafeLogger {
private:
    std::ofstream file;
    std::mutex mtx;

public:
    // 构造函数：程序启动时，只打开一次文件！
    SafeLogger(const std::string& filename) {
        file.open(filename, std::ios::app);
        if (!file.is_open()) {
            std::cerr << "严重错误：无法打开日志文件！" << std::endl;
        }
    }

    // 析构函数：程序退出时，自动关闭文件
    ~SafeLogger() {
        if (file.is_open()) {
            file.close();
        }
    }

    // 提供一个写日志的函数，供所有线程调用
    void write(const std::string& message) {
        // 加锁：确保同一瞬间只有一个线程能向 file 写入
        std::lock_guard<std::mutex> lock(mtx);

        if (file.is_open()) {
            file << message << std::endl;
            // 对于后台程序，写完最好立刻 flush，防止程序意外崩溃时内容还留在内存里没写进硬盘
            file.flush();
        }
    }
};

#endif