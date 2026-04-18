#pragma once
#include <sys/stat.h>
#include <sys/types.h>
#include <json/json.h>
#include <ctime>
#include <fstream>
#include <iostream>
namespace LogUtility{
    //与时间相关工具
    class Date{
    public:
        static time_t Now(){return time(nullptr);}
    };
    //与文件相关工具
    class File{
    public:
        static bool Exists(const std::string& fileName){
            struct stat st;
            return 0 == stat(fileName.c_str(),&st);
        }
        static std::string Path(const std::string& fileName){
            if(fileName.empty()){
                return "";
            }
            int pos = fileName.find_last_of("/\\");
            if(pos!=std::string::npos){
                //包含pos位置的字符
                return fileName.substr(0,pos+1);
            }
            return "";
        }
        static void CreateDirectory(const std::string& pathName){
            if(pathName.empty()){
                return;
            }
            if(Exists(pathName)){
                return;
            }
            //文件不存在，创建
            size_t pos = 0;
            size_t index = 0;
            size_t size = pathName.size();
            while(index<size){
                pos = pathName.find_first_of("/\\",index);
                //当前已经是最后一级路径，直接创建
                if(pos==std::string::npos){
                    mkdir(pathName.c_str(),0755);
                    return;
                }
                //防止第一个字符为'/'或'\'
                if(pos == index){
                    index = pos+1;
                    continue;
                }
                std::string subPath = pathName.substr(0,pos);
                if(subPath=="."||subPath==".."){
                    index = pos+1;
                    continue;
                }
                //当前前缀路径已经存在
                if(Exists(subPath)){
                    index = pos+1;
                    continue;
                }
                mkdir(subPath.c_str(),0755);
                index = pos+1;
            }
        }
        static int64_t FileSize(const std::string& fileName){
            struct stat s;
            if(stat(fileName.c_str(),&s)){
                return -1;
            }
            return s.st_size;
        }
        static bool getContent(std::string& content,const std::string& fileName){
            std::ifstream ifs(fileName,std::ios::binary);
            if(!ifs.is_open()){
                return false;
            }
            content.resize(FileSize(fileName));
            ifs.seekg(0,std::ios::beg);
            ifs.read(&(content[0]),FileSize(fileName));
            ifs.close();
            return true;
        }
    };
    class JsonUtil{
    public:
        static bool serialize(const Json::Value& value,std::string& str){
            Json::StreamWriterBuilder swb;
            str = Json::writeString(swb,value);
            return !str.empty();
        }
        static bool unserialize(const std::string& str, Json::Value& value){
            Json::CharReaderBuilder crb;
            std::istringstream is(str);
            std::string errs;
            return Json::parseFromStream(crb,is,&value,&errs);
        }
    };
    class LogConfigData{
    public:
        static LogConfigData& getJsonData(){
            static LogConfigData jsonData;
            return jsonData;
        }
        std::string getContent()const{
            return content;
        }
    private:
        LogConfigData(){
            bool res = LogUtility::File::getContent(content,configName);
            std::cout<<content<<std::endl;
            if(!res){
                std::cerr<<"读取配置文件["<<configName<<"]"<<" failed..."<<std::endl;
                return;
            }
            Json::Value value;
            JsonUtil::unserialize(content,value);
            bufferSize = value["buffer_size"].asInt64();
            threshold = value["threshold"].asInt64();
            linearGrowth = value["linear_growth"].asInt64();
            flushLogState = value["flush_log"].asInt64();
            backEndIp = value["backup_addr"].asString();
            backEndPort = value["backup_port"].asInt();
            threadSize = value["thread_count"].asInt();
        }
    public:
        std::string content;
        std::string configName = "../../Config/LogConfig.conf";
        size_t bufferSize;//缓冲区初始容量
        size_t threshold;//倍数扩容阈值
        size_t linearGrowth;//线性增长容量
        size_t flushLogState;//控制日志同步到磁盘的时机（1：fflush,2：fsync）
        std::string backEndIp;
        uint16_t backEndPort;
        size_t threadSize;
    };
}