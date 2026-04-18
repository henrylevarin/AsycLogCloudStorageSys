#pragma once
#include <pthread.h>
#include <unordered_map>
#include "ServerUtility.h"
//文件信息
struct StorageInfo{
    time_t mtime;
    time_t atime;
    size_t fsize;
    std::string fileStoragePath;    //文件存储路径
    std::string url;            //请求URL中的资源路径(前缀+文件名称)
    bool isValid = false;
    StorageInfo(){}
    StorageInfo(const std::string& fileStoragePath_):
        fileStoragePath(fileStoragePath_)
    {
        if(!ServerUtility::FileUtil::exists(fileStoragePath)){
            isValid = false;
            return;
        }
        fsize = ServerUtility::FileUtil::FileSize(fileStoragePath);
        atime = ServerUtility::FileUtil::lastAccessTime(fileStoragePath);
        mtime = ServerUtility::FileUtil::lastModifyTime(fileStoragePath);
        url = ServerUtility::ServerConfigData::getInstance().downloadPrefix + ServerUtility::FileUtil::getLastName(fileStoragePath);
        isValid = true;
    }
    StorageInfo(time_t mtime_, time_t atime_, size_t fsize_,const std::string& fileStoragePath_, std::string url_):
        mtime(mtime_),
        atime(atime_),
        fsize(fsize_),
        fileStoragePath(fileStoragePath_),
        url(url_),
        isValid(true)
    {

    }
};
//文件信息管理
class DataManager{
public:
    static DataManager& getInstance(){
        static DataManager dataManager;
        return dataManager;
    }
private:
    DataManager(){
        //LoggerManager::GetInstance().GetLogger("asynclogger")->INFO(__FILE__,__LINE__,"dataManage start...");
        fileInfoStoragePath = ServerUtility::ServerConfigData::getInstance().fileInfoStoragePath;
        pthread_rwlock_init(&rwlock,nullptr);
        buildFileInfoMap();
    }
public:
    //存文件url到文件信息的映射
    bool insertIntoMap(const StorageInfo& info){
        pthread_rwlock_wrlock(&rwlock);
        storageInfoMap[info.url] = info;
        pthread_rwlock_unlock(&rwlock);
        //持久化到json文件
        if(!mapSerialize()){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"persist message insert start");
            return false;
        }
        //LoggerManager::GetInstance().GetLogger("asynclogger")->INFO(__FILE__,__LINE__,"persist message success");
        return true;
    }
//根据文件存储路径获取其中一个文件信息
bool getFileInfoByStoragePath(const std::string& storagePath, StorageInfo& info){
    pthread_rwlock_rdlock(&rwlock);
    for(auto& e: storageInfoMap){
        if(e.second.fileStoragePath == storagePath){
            info = e.second;
            pthread_rwlock_unlock(&rwlock);
            return true;
        }
    }
    pthread_rwlock_unlock(&rwlock);
    return false;
}
bool getFileInfoByUrl(const std::string& url,StorageInfo& info){
    auto it = storageInfoMap.find(url);
    if(it == storageInfoMap.end()){
        //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"getOneByUrl failed");
        return false;
    }
    //LoggerManager::GetInstance().GetLogger("asynclogger")->INFO(__FILE__,__LINE__,"getOneByUrl success");
    info = storageInfoMap[url];
    return true;
}
bool getAllFileInfo(std::vector<StorageInfo>& arr){
    pthread_rwlock_rdlock(&rwlock);
    for(auto& e:storageInfoMap){
        arr.push_back(e.second);
    }
    pthread_rwlock_unlock(&rwlock);
    return true;
}
//从存储文件信息的文件建立map数据
bool buildFileInfoMap(){
    std::cout<<"---------building map--------------"<<std::endl;
    if(!ServerUtility::FileUtil::exists(fileInfoStoragePath)){
        std::cout<<fileInfoStoragePath<<" not exists"<<std::endl;
        std::cout<<"---------building end--------------"<<std::endl;
        return false;
    }
    std::string body;
    if(!ServerUtility::FileUtil::getContent(fileInfoStoragePath,body)){
        std::cout<<fileInfoStoragePath<<"获取内容失败:"<<body<<std::endl;
        std::cout<<"---------building end--------------"<<std::endl;
        return false;
    }
    std::cout<<body<<std::endl;
    Json::Value value;
    ServerUtility::JsonUtil::unserialize(body,value);
    for(int i = 0;i<value.size();i++){
        StorageInfo info(value[i]["mtime_"].asInt(),value[i]["atime_"].asInt(),value[i]["fsize_"].asInt(),value[i]["storage_path_"].asString(),value[i]["url_"].asString());
        insertIntoMap(info);
    }
    std::cout<<"---------building end--------------"<<std::endl;
    return true;
}
//获取map信息序列化成json序列
bool mapSerialize(){
    //LoggerManager::GetInstance().GetLogger("asynclogger")->INFO(__FILE__,__LINE__,"message storage start");
    std::vector<StorageInfo> arr;
    if(!getAllFileInfo(arr)){
        //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"GetAll fail,can't get StorageInfo");
        return false;
    }
    pthread_rwlock_wrlock(&rwlock);
    Json::Value value;
    for(auto& e:arr){
        Json::Value item;
        item["mtime_"] = (Json::Int64)e.mtime;
        item["atime_"] = (Json::Int64)e.atime;
        item["fsize_"] = (Json::Int64)e.fsize;
        item["url_"] = e.url.c_str();
        item["storage_path_"] = e.fileStoragePath.c_str();
        value.append(item); // 作为数组
    }
    // 序列化
    std::string body;
    ServerUtility::JsonUtil::serialize(value, body);
    //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"GetAll fail,can't get StorageInfo");    //打印序列化后的文件信息
    // 写入文件
    if (!ServerUtility::FileUtil::setContent(fileInfoStoragePath,body.c_str(),body.size())){
        return false;
    }
    //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"GetAll fail,can't get StorageInfo");
    //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"GetAll fail,can't get StorageInfo");
    return true;
}

bool updateFileInfo(const StorageInfo& info){
    pthread_rwlock_wrlock(&rwlock);
    storageInfoMap[info.url] = info;
    pthread_rwlock_unlock(&rwlock);
    if(!mapSerialize()){
        //LoggerManager::GetInstance().GetLogger("asynclogger")->WARN(__FILE__,__LINE__,"storage failed");
        return false;
    }
    //LoggerManager::GetInstance().GetLogger("asynclogger")->INFO(__FILE__,__LINE__,"storage success");
    return true;
}
private:
    std::string fileInfoStoragePath;
    pthread_rwlock_t rwlock;
    std::unordered_map<std::string, StorageInfo> storageInfoMap;
    bool needPersist;
};
