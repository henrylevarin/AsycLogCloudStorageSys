#pragma once
#include <atomic>
#include <mutex>
#include <memory>
#include <cstdarg>
#include <vector>
#include <iostream>
#include "LogLevel.h"
#include "LogFlush.h"
#include "LogEvent.h"
#include "AsyncWorker.h"
#include "ThreadPool.h"
#include "ClientBackupLog.h"

class AsyncLogger{
public:
    using ptr = std::shared_ptr<AsyncLogger>;

    AsyncLogger(const std::string& loggerName_, 
                std::vector<LogFlush::ptr>& flushs_, 
                AsyncType asyncType_):
        loggerName(loggerName_),
        flushs(flushs_.begin(), flushs_.end()),
        asyncWorker(std::make_shared<AsyncWorker>(std::bind(&AsyncLogger::realFlush, this, std::placeholders::_1), asyncType_))
    {
    }

    virtual ~AsyncLogger(){};

    std::string Name(){
        return loggerName;
    }

    void Debug(const std::string& file, size_t line, const std::string format,...){
        va_list va;
        va_start(va, format);
        char* ret;
        int r = vasprintf(&ret, format.c_str(), va);
        va_end(va);
        createMessage(LogLevel::Level::DEBUG, file, line, ret);
        free(ret);
        ret = nullptr;
    }

    void INFO(const std::string& file, size_t line, const std::string format,...){
        va_list va;
        va_start(va, format);
        char* ret;
        int r = vasprintf(&ret, format.c_str(), va);
        va_end(va);
        createMessage(LogLevel::Level::INFO, file, line, ret);
        free(ret);
        ret = nullptr;
    }

    void WARN(const std::string& file, size_t line, const std::string format,...){
        va_list va;
        va_start(va, format);
        char* ret;
        int r = vasprintf(&ret, format.c_str(), va);
        va_end(va);
        createMessage(LogLevel::Level::WARN, file, line, ret);
        free(ret);
        ret = nullptr;
    }

    void ERROR(const std::string& file, size_t line, const std::string format,...){
        va_list va;
        va_start(va, format);
        char* ret;
        int r = vasprintf(&ret, format.c_str(), va);
        va_end(va);
        createMessage(LogLevel::Level::ERROR, file, line, ret);
        free(ret);
        ret = nullptr;
    }

    void FATAL(const std::string& file, size_t line, const std::string format,...){
        va_list va;
        va_start(va, format);
        char* ret;
        int r = vasprintf(&ret, format.c_str(), va);
        va_end(va);
        createMessage(LogLevel::Level::FATAL, file, line, ret);
        free(ret);
        ret = nullptr;
    }

    // 刷新：等待所有日志写入文件
    void flush(){
        asyncWorker->flush();
    }

private:
    void createMessage(LogLevel::Level level, const std::string& file, size_t line, char* ret){
        LogEvent event(level, file, loggerName, line, ret);
        std::string data = event.format();

        if(level == LogLevel::Level::FATAL || level == LogLevel::Level::ERROR){
            try{
                ThreadPool& pool = ThreadPool::getInstance();
                auto ret = pool.enqueue(&startBackup, data);
                ret.get();
            }catch(...){
                std::cout << __FILE__ << __LINE__ << "thread pool closed" << std::endl;
            }    
        }

        PutDataIntoBuffer(data.c_str(), data.size());
    }

    void PutDataIntoBuffer(const char* data, size_t len){
        asyncWorker->push(data, len);
    }

    void realFlush(Buffer& buffer){
        if(flushs.empty()){
            return;
        }
        for(auto& f : flushs){
            f->Flush(buffer.readBegin(), buffer.readableSize());
        }
    }

private:
    std::mutex mx;
    std::string loggerName;
    std::vector<LogFlush::ptr> flushs;
    AsyncWorker::ptr asyncWorker;
};

class AsyncLoggerBuilder{
public:
    using ptr = std::shared_ptr<AsyncLoggerBuilder>;

    void buildLoggerName(const std::string& name){
        loggerName = name;
    }

    void buildLopperType(AsyncType type){
        asyncType = type;
    }

    template<typename FlushType, typename... Args>
    void buildLoggerFlush(Args&& ...args){
        flushs.emplace_back(LogFLushFactory::createLog<FlushType>(std::forward<Args>(args)...));
    }

    AsyncLogger::ptr Build(){
        if(loggerName.empty()){
            loggerName = "asyncLogger";
        }
        if(flushs.empty()){
            flushs.emplace_back(std::make_shared<StdoutFlush>());
        }
        return std::make_shared<AsyncLogger>(loggerName, flushs, asyncType);
    }

protected:
    std::string loggerName = "asyncLogger";
    std::vector<LogFlush::ptr> flushs;
    AsyncType asyncType = AsyncType::ASYNC_SAFE;
};