#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <queue>
#include <iostream>
#include "LogUtility.h"
class ThreadPool{
public:
    static ThreadPool& getInstance(){
        LogUtility::LogConfigData& configData = LogUtility::LogConfigData::getJsonData();
        static ThreadPool pool(configData.threadSize);
        return pool;
    }
private:
    ThreadPool(size_t threadNum):
        stop(false)
    {
        for(int i = 0;i<threadNum;i++){
            workers.emplace_back([this](){
                while(1){
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(mx);
                        cond.wait(lock,[this](){return stop||!tasks.empty();});
                        if(stop&&tasks.empty()){
                            return;
                        }
                        task = std::move(tasks.front());
                        tasks.pop();
                    }
                    //在锁释放后再执行任务
                    task();
                }
            });
            std::cout<<workers.size()<<":"<<workers.back().get_id()<<std::endl;
        }
    }
public:
    template<typename Func,typename ...Args>
    auto enqueue(Func&& func, Args&& ...args)
        ->std::future<typename std::result_of<Func&&(Args&&...)>::type>{
        using returnType = typename std::result_of<Func&&(Args&&...)>::type;
        auto task = std::make_shared<std::packaged_task<returnType()>>(
            std::bind(std::forward<Func>(func),std::forward<Args>(args)...));
        std::future<returnType> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(mx);
            if(stop){
                throw "threadPool stopped...";
            }
            tasks.emplace([task](){(*task)();});
        }
        cond.notify_one();
        return res;
    }
    ~ThreadPool(){
        {
            std::unique_lock<std::mutex> lock(mx);
            stop = true;
        }
        cond.notify_all();
        for(std::thread& worker:workers){
            worker.join();
        }
    }
private:
    bool stop = false;
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex mx;
    std::condition_variable cond;
};