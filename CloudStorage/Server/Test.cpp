#include "Service.h"
#include "../../Log/LoggerManager.h"
#include "../../Log/LogMicro.h"
int main(){
    std::shared_ptr<AsyncLoggerBuilder> Glb = std::make_shared<AsyncLoggerBuilder>();
    Glb->buildLoggerName("ljw");
    Glb->buildLoggerFlush<FileFlush>("../../LogFile/FileFlush.log");
    LoggerManager& loggerManager = LoggerManager::GetInstance();
    loggerManager.AddLogger(Glb->Build());
    AsyncLogger::ptr logger = LoggerManager::GetInstance().GetLogger("ljw");
    Service s;
    s.run();
    return 0;
}