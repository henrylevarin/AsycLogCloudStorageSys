#pragma once
#include <memory>
#include <thread>
#include <chrono>
#include <sstream>
#include "LogLevel.h"
#include "LogUtility.h"
class LogEvent{
public:
    using ptr = std::shared_ptr<LogEvent>;
    LogEvent() = default;
    LogEvent(LogLevel::Level level_,
            const std::string& fileName_,
            const std::string& loggerName_,
            size_t lineNum_,
            const std::string& content_
            ):
        level(level_),
        fileName(fileName_),
        LoggerName(loggerName_),
        lineNum(lineNum_),
        content(content_),
        tid(std::this_thread::get_id()),
        time(LogUtility::Date::Now())
        {
        }
    std::string format(){
        std::stringstream ss;
        //将时间格式化为时分秒格式  
        struct tm t;
        time = LogUtility::Date::Now();
        localtime_r(&time,&t);
        
        // 获取毫秒
        auto now = std::chrono::system_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        
        char buf[128];
        strftime(buf,sizeof(buf),"%H:%M:%S",&t);
        
        std::string temp1 = "[" + std::string(buf) + "." + std::to_string(ms.count()) + "][";
        std::string temp2 = "]["+std::string(LogLevel::getLevelName(level))+"]["+LoggerName+"]["+fileName+"]:"+content+"\n";
        ss<<temp1<<tid<<temp2;
        return ss.str();
    }   
public:
    size_t lineNum;
    time_t time;
    std::string fileName;
    std::string LoggerName;
    std::string content;
    std::thread::id tid;
    LogLevel::Level level;
};