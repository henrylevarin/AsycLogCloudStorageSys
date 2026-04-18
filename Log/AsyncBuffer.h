#pragma once
#include <string>
#include <vector>
#include "LogUtility.h"

class Buffer{
public:
    Buffer():
        writePos(0),
        readPos(0)
    {
        LogUtility::LogConfigData& configData = LogUtility::LogConfigData::getJsonData();
        buffer.resize(configData.bufferSize);
    }
    void push(const char* data,size_t len){
        toBeEnough(len);
        std::copy(data,data+len,&buffer[writePos]);
        writePos += len;
    }
    void swapBuffer(Buffer& Buffer_){
        buffer.swap(Buffer_.buffer);
        std::swap(readPos,Buffer_.readPos);
        std::swap(writePos,Buffer_.writePos);
    }
    void reset(){
        readPos = 0;
        writePos =0;
    }
    char* readBegin(){
        return &buffer[readPos];
    }
    bool isEmpty(){
        return readPos == writePos;
    }
    size_t readableSize() const{
        return writePos-readPos;
    }
    size_t writeableSize() const{
        return buffer.size()-writePos;
    }
    void moveWritePos(size_t len){
        if(writeableSize()<len){
            return;
        }
        writePos += len;
    }
    void moveReadPos(size_t len){
        if(readableSize()<len){
            return;
        }
        writePos += len;
    }
    void getStatus(){
        Json::Value value;
        value["bufferSize:"] = buffer.size();
        value["readPos"] = readPos;
        value["writePos"] = writePos;
        std::string status;
        LogUtility::JsonUtil::serialize(value,status);
        std::cout<<status<<std::endl;
    }
protected:
    void toBeEnough(size_t len){
        int bufferSize = buffer.size();
        //当前空间不足
        if(len> writeableSize()){
            LogUtility::LogConfigData& configData = LogUtility::LogConfigData::getJsonData();
            if(buffer.size()<configData.threshold){
                //未达到容量上限，在原来的基础上增加两倍
                buffer.resize(2*buffer.size()+bufferSize);
            }else{
                buffer.resize(configData.linearGrowth+bufferSize);
            }
        }
    }
protected:
    std::vector<char> buffer;
    size_t writePos;
    size_t readPos;
};