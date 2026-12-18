#include "logger.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

std::string formatTime(const std::tm& tm, const char* fmt) {
    std::ostringstream oss;
    oss << std::put_time(&tm, fmt);
    return oss.str();
}

}  // namespace

Logger& Logger::GetInstance() {
    static Logger logger;
    return logger;
}

Logger::Logger() {
    // 启动写日志线程
    worker_ = std::thread(&Logger::WriteLoop, this);
}

Logger::~Logger() {
    Entry e;
    e.quit = true;
    lckQue_.Push(e);
    worker_.join();
}

void Logger::Log(LogLevel level, std::string msg) {
    Entry e;
    e.level = level;
    e.time = std::time(nullptr);
    e.msg = std::move(msg);
    lckQue_.Push(e);
}

void Logger::WriteLoop() {
    std::ofstream ofs;
    std::string cur_date;

    for (;;) {
        // 队列为空时在这里阻塞，不占 CPU
        Entry e = lckQue_.Pop();
        if (e.quit) {
            return;
        }

        std::tm tm{};
        localtime_r(&e.time, &tm);

        // 只在日期变化(或上次打开失败)时才重新打开文件
        const std::string date = formatTime(tm, "%Y-%m-%d");
        if (date != cur_date || !ofs.is_open()) {
            ofs.close();
            ofs.clear();
            ofs.open(date + ".txt", std::ios::app);
            if (!ofs) {
                std::cerr << "open log file error: " << date << ".txt" << std::endl;
                continue;  // 丢掉这条，下一条再重试，线程不退出
            }
            cur_date = date;
        }

        ofs << formatTime(tm, "%H:%M:%S") << " => [" << (e.level == INFO ? "info" : "error") << "] " << e.msg << '\n';
        ofs.flush();
        if (!ofs) {
            std::cerr << "write log error: " << cur_date << ".txt" << std::endl;
            ofs.close();  // 下一条重新打开
        }
    }
}
