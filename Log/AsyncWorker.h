#pragma once
#include <atomic>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <functional>
#include <iostream>
#include "AsyncBuffer.h"
enum class AsyncType{
    ASYNC_SAFE,
    ASYNC_UNSAFE
};
using functor = std::function<void(Buffer&)>;
class AsyncWorker{
public:
    using ptr = std::shared_ptr<AsyncWorker>;
    AsyncWorker(const functor& cb,AsyncType asyncType_):
        callBack(cb),
        asyncType(asyncType_),
        stop(false),
        thread(std::thread(&AsyncWorker::threadEntry,this))
    {

    }
    void push(const char* data, size_t len){
        std::unique_lock<std::mutex> lock(producerMx);
        if(asyncType == AsyncType::ASYNC_SAFE){
            producerCond.wait(lock,[&](){return len<=producerBuffer.writeableSize();});
        }
        producerBuffer.push(data,len);
        {
            std::unique_lock<std::mutex> lock(consumerMx);
            consumerCond.notify_one();
        }
    }

    // 刷新：等待所有数据处理完成
    void flush(){
        std::unique_lock<std::mutex> lock(producerMx);
        // 通知消费者处理剩余数据
        consumerCond.notify_one();
        // 等待缓冲区清空
        producerCond.wait(lock, [this](){
            return producerBuffer.isEmpty();
        });
    }
    ~AsyncWorker(){
        stop = true;
        consumerCond.notify_all();
        thread.join();
    }
private:
    void threadEntry(){
        while(!stop){
            {
                std::unique_lock<std::mutex> lock(producerMx);
                consumerCond.wait(lock,[this](){return stop||!producerBuffer.isEmpty();});
                consumerBuffer.swapBuffer(producerBuffer);
                if(asyncType == AsyncType::ASYNC_SAFE){
                    producerCond.notify_one();
                }
            }
            callBack(consumerBuffer);
            consumerBuffer.reset();
            if(stop&&producerBuffer.isEmpty()){
                return;
            }
        }
    }
private:
    AsyncType asyncType;
    std::atomic<bool> stop;
    std::mutex producerMx;
    std::mutex consumerMx;
    Buffer producerBuffer;
    Buffer consumerBuffer;
    std::condition_variable producerCond;
    std::condition_variable consumerCond;
    functor callBack;
    std::thread thread;
};