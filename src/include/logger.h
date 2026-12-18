#pragma once
#include <cstdio>
#include <ctime>
#include <string>
#include <thread>

#include "lockqueue.h"

// 日志级别随每条消息一起传入 Log()，避免多线程下 "先设级别、再写日志" 两步之间被串掉
#define LOG_INFO(logmsgformat, ...)                           \
    do {                                                      \
        char c[1024] = {0};                                   \
        snprintf(c, sizeof(c), logmsgformat, ##__VA_ARGS__);  \
        Logger::GetInstance().Log(INFO, c);                   \
    } while (0)

#define LOG_ERR(logmsgformat, ...)                            \
    do {                                                      \
        char c[1024] = {0};                                   \
        snprintf(c, sizeof(c), logmsgformat, ##__VA_ARGS__);  \
        Logger::GetInstance().Log(ERROR, c);                  \
    } while (0)

enum LogLevel {
    INFO,   // 普通信息
    ERROR,  // 错误信息
};

// 异步日志：调用方只把消息放进队列，由后台线程负责写文件
class Logger {
public:
    static Logger& GetInstance();
    void Log(LogLevel level, std::string msg);

private:
    struct Entry {
        LogLevel level = INFO;
        std::time_t time = 0;
        std::string msg;
        bool quit = false;  // 退出标记，队列里排在它前面的消息都会先被写完
    };

    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void WriteLoop();

    LockQueue<Entry> lckQue_;
    std::thread worker_;  // 必须声明在 lckQue_ 之后，保证线程启动时队列已构造完成
};
