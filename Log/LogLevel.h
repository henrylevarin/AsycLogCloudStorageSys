#pragma once
#include <string>
class LogLevel{
public:
    enum class Level{DEBUG,INFO,WARN,ERROR,FATAL};
    static std::string getLevelName(Level level){
        switch(level){
            case Level::DEBUG:
                return "DEBUG";
            case Level::INFO:
                return "INFO";
            case Level::WARN:
                return "WARN";
            case Level::ERROR:
                return "ERROR";
            case Level::FATAL:
                return "FATAL";
            default:
                return "UNKNOWN";
        }
        return "UNKNOWN";
    }
};