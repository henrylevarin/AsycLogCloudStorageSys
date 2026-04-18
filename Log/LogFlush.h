#pragma once
#include <fstream>
#include <memory>
#include <unistd.h>
#include "LogUtility.h"
//日志刷写方式
//接口类
class LogFlush{
public:
    using ptr = std::shared_ptr<LogFlush>;
    virtual ~LogFlush() {};
    virtual void Flush(const char* data,size_t len){}
};
//标准输出
class StdoutFlush:public LogFlush{
public:
    using ptr = std::shared_ptr<StdoutFlush>;
    void Flush(const char* data,size_t len) override{
        std::cout.write(data,len);
    }
};
//文件
class FileFlush:public LogFlush{
public:
    using ptr = std::shared_ptr<FileFlush>;
    FileFlush(const std::string& fileName){
        LogUtility::File::CreateDirectory(LogUtility::File::Path(fileName));
        fs = fopen(fileName.c_str(),"ab");
        if(fs == NULL){
            std::cout<<__FILE__<<__LINE__<<"open log failed..."<<std::endl;
        }
    }
    void Flush(const char* data,size_t len) override{
        fwrite(data,1,len,fs);
        if(ferror(fs)){
            std::cout<<__FILE__<<__LINE__<<"write log failed..."<<std::endl;
        }
        LogUtility::LogConfigData configData = LogUtility::LogConfigData::getJsonData();
        if(configData.flushLogState == 1){
            fflush(fs);
        }else if(configData.flushLogState == 2){
            fflush(fs);
            fsync(fileno(fs));
        }
    }
private:
    std::string fileName;
    FILE* fs = nullptr;
};
//滚动文件
class RollFileFlush:public LogFlush{
public:
    using ptr = std::shared_ptr<RollFileFlush>;
    RollFileFlush(const std::string& baseName_,size_t maxSize_):
        baseName(baseName_),
        maxSize(maxSize_)
    {
        LogUtility::File::CreateDirectory(LogUtility::File::Path(baseName));
    }
    void Flush(const char* data,size_t len) override{
        initLogFile();
        fwrite(data,1,len,fs);
        if(ferror(fs)){
            std::cout<<__FILE__<<__LINE__<<"write log failed..."<<std::endl;
        }
        curSize += len;
        LogUtility::LogConfigData& configData = LogUtility::LogConfigData::getJsonData();
        if(configData.flushLogState == 1){
            fflush(fs);
        }else if(configData.flushLogState == 2){
            fflush(fs);
            fsync(fileno(fs));
        }
    }
private:
    void initLogFile(){
        if(fs==NULL||curSize>=maxSize){
            if(fs!=NULL){
                fclose(fs);
                fs = NULL;
            }
            std::string fileName = createFileName();
            fs = fopen(fileName.c_str(),"ab");
            if(fs==NULL){
                std::cout<<__FILE__<<__LINE__<<"open file failed..."<<std::endl;
            }
            curSize = 0;
        }
    }
    std::string createFileName(){
        time_t time = LogUtility::Date::Now();
        struct tm t;
        localtime_r(&time,&t);
        std::string fileName = baseName;
        fileName += std::to_string(t.tm_year+1900);
        fileName += std::to_string(t.tm_mon+1);
        fileName += std::to_string(t.tm_mday+1);
        fileName += std::to_string(t.tm_hour+1);
        fileName += std::to_string(t.tm_min+1);
        fileName += std::to_string(t.tm_sec+1) + "-" + std::to_string(cnt++) + ".log";
        return fileName;
    }
private:
    size_t cnt = 1;
    size_t curSize = 0;
    size_t maxSize;
    std::string baseName;
    FILE* fs = NULL;
};


class LogFLushFactory{
public:
    using ptr = std::shared_ptr<LogFLushFactory>;
    template <typename FlushType,typename ...Args>
    static std::shared_ptr<LogFlush> createLog(Args&& ...args){
        return std::make_shared<FlushType>(std::forward<Args>(args)...);
    }
};