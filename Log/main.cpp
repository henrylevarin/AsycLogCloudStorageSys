#include "LogUtility.h"
#include "LogEvent.h"
#include "LogFlush.h"
#include "ThreadPool.h"
#include "AsyncBuffer.h"
#include "LoggerManager.h"
#define Debug(fmt,...) Debug(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define INFO(fmt,...) INFO(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define WARN(fmt,...) WARN(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define ERROR(fmt,...) ERROR(__FILE__,__LINE__,fmt,##__VA_ARGS__)
#define FATAL(fmt,...) FATAL(__FILE__,__LINE__,fmt,##__VA_ARGS__)

int main(){
    std::shared_ptr<AsyncLoggerBuilder> Glb(new AsyncLoggerBuilder());
    Glb->buildLoggerName("henrylogger");
    //Glb->buildLoggerFlush<FileFlush>("../LogFile/FileFlush.log");
    Glb->buildLoggerFlush<StdoutFlush>();
    LoggerManager& loggerManager = LoggerManager::GetInstance();
    loggerManager.AddLogger(Glb->Build());
    AsyncLogger::ptr logger = LoggerManager::GetInstance().GetLogger("henrylogger");
    std::cout<<logger->Name()<<std::endl;
    int size = 1000;
    while(size-->0){
        logger->Debug("hello world");
        logger->INFO("hello world");
        logger->WARN("hello world");
        //logger->ERROR("hello world");
        //logger->FATAL("hello world");
    }
    
    // 等待异步日志刷写完成
    logger->flush();
    
    return 0;
}

