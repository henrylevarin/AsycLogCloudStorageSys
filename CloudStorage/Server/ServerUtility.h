#pragma once 
#include <sstream>
#include <memory>
#include <iostream>
#include <filesystem>
#include <string>
#include <sys/stat.h>
#include <vector>
#include <fstream>
#include "../../include/bundle.h"
#include "../../Log/LoggerManager.h"
namespace ServerUtility{
//json tools
class JsonUtil{
public:
    static bool serialize(const Json::Value& value,std::string& content){
        Json::StreamWriterBuilder swb;
        content = Json::writeString(swb,value);
        return true;
    }
    static bool unserialize(const std::string& content,Json::Value& value){
        std::stringstream ss;
        ss.write(content.c_str(),content.size());
        Json::CharReaderBuilder crb;
        std::string errs;
        Json::parseFromStream(crb,ss,&value,&errs);
        return true;
    }
};
// file Utility
class FileUtil{
public:
    static size_t FileSize(const std::string& fileName){
        struct stat st;
        if(stat(fileName.c_str(),&st)){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"FileSize error  %s",fileName.c_str());
            return -1;
        }
        return st.st_size;
    }

    static time_t lastAccessTime(const std::string& fileName){
        struct stat st;
        if(stat(fileName.c_str(),&st)){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"lastAccessTime error  %s",fileName.c_str());
            return -1;
        }
        return st.st_atime;
    }

    static time_t lastModifyTime(const std::string& fileName){
        struct stat st;
        if(stat(fileName.c_str(),&st)){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"lastModifyTime error  %s",fileName.c_str());
            return -1;
        }
        return st.st_mtime;
    }
    
    static std::string getLastName(const std::string& fileName){
        size_t pos = fileName.find_last_of("/\\");
        if(pos == std::string::npos){
            return fileName;
        }
        return fileName.substr(pos+1);
    }

    static bool getPosLen(const std::string& fileName,std::string& content,size_t pos,size_t len){
        if(pos+len>FileSize(fileName)){
            return false;
        }
        std::ifstream ifs(fileName.c_str(),std::ios_base::binary);
        if(!ifs.is_open()){
            return false;
        }
        content.resize(len);
        ifs.seekg(pos,std::ios_base::beg);
        ifs.read(&content[0],len);
        if(!ifs.good()){
            ifs.close();
            return false;
        }
        ifs.close();
        return true;
    }

    static bool getContent(const std::string& fileName,std::string& content){
        return getPosLen(fileName,content,0,FileSize(fileName));
    }

    static bool setContent(const std::string& fileName,const char* content,size_t len){
        std::ofstream ofs(fileName.c_str(),std::ios_base::binary);
        if(!ofs.is_open()){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"setContent error  %s",fileName.c_str());
            return false;
        }
        ofs.write(&content[0],len);
        if(!ofs.good()){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"setContent error  %s",fileName.c_str());
            ofs.close();
            return false;
        }
        ofs.close();
        return true;
    }

    static bool compress(const std::string& fileName, const std::string& content, int format){
        std::string packed = bundle::pack(format,content);
        if(packed.size()==0){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"compress error  %d",format);
            return false;
        }
        if(!FileUtil::setContent(fileName,packed.c_str(),packed.size())){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"compress error  %d",format);
            return false;
        }
        return true;
    }

    static bool uncompress(const std::string& fileName,const std::string& downloadPath){
        std::string body;
        if(!getContent(fileName,body)){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"uncompress error  %s",downloadPath);
            return false;
        }
        std::string unpacked = bundle::unpack(body);
        if(!setContent(downloadPath,unpacked.c_str(),unpacked.size())){
            //LoggerManager::GetInstance().GetLogger("asynclogger")->Debug(__FILE__,__LINE__,"uncompress error  %s",downloadPath);
            return false;
        }
        return true;
    }

    static bool exists(const std::string& fileName){
        return std::filesystem::exists(fileName);
    }

    static bool createDirectory(const std::string& dir){
        if(exists(dir)){
            return true;
        }
        return std::filesystem::create_directories(dir);
    }

    static bool scanDirectory(const std::string& fileName,std::vector<std::string>& arr){
        for(auto& p:std::filesystem::directory_iterator(fileName)){
            if(std::filesystem::is_directory(p)){
                continue;
            }
            arr.push_back(std::filesystem::path(p).relative_path().string());
        }
        return true;
    }
    
    //0-15  ->  '0'（55）-'9' 'A'（48）-'F'
    static unsigned char ToHex(unsigned char x){
        return x>9?x+55:x+48;
    }

    //把对应字符转换为数字
    static unsigned char FromHex(unsigned char x){
        unsigned char y;
        if(x>='A'&&x<='Z'){
            y = x - 'A' + 10;
        }else if(x>='a'&&x<='z'){
            y = x-'a'+10;
        }else if(x>='0'&&x<='9'){
            y = x - '0';
        }else{
            assert(0&&"illegal x");
        }
        return y;
    }
    //将编码后的请求url中的字符'%xx'解码，恢复成正常的url
    static std::string urlDecode(const std::string& str){
        std::string strTemp;
        size_t len = str.size();
        for(size_t i = 0;i<len;i++){
            if(str[i]=='%'){
                assert(i+2<len);
                unsigned char high = FromHex((unsigned char)str[++i]);
                unsigned char low = FromHex((unsigned char)str[++i]);
                strTemp += high*16+low;
            }else{
                strTemp += str[i];
            }
        }
        return strTemp;
    }
};
//cloudStorage server config data
class ServerConfigData{
public: 
    static ServerConfigData& getInstance(){
        static ServerConfigData  data;
        return data;
    }
private:
    ServerConfigData(){ 
        Json::Value value;
        std::ifstream ifs(configName);
        size_t fileSize = FileUtil::FileSize(configName);
        if(fileSize == -1){
            std::cout<<"配置文件："<<configName<<" 大小读取错误"<<std::endl;
            return;
        }
        if(!ifs.is_open()){
            std::cout<<"配置文件："<<configName<<" 无法打开"<<std::endl;
            return;
        }
        content.resize(fileSize);
        ifs.read(&content[0],fileSize);
        JsonUtil::unserialize(content,value);

        ip = value["server_ip"].asString();
        port = value["server_port"].asInt();
        lowStorageDir = value["low_storage_dir"].asString();
        deepStorageDir = value["deep_storage_dir"].asString();
        downloadPrefix = value["download_prefix"].asString();
        fileInfoStoragePath = value["storage_info"].asString();
        bundleFormat = value["bundle_format"].asInt();
    }   
public:
    std::string content;
    std::string configName = "../../Config/Storage.conf";
    std::string ip;
    uint16_t port;
    std::string lowStorageDir;
    std::string deepStorageDir;
    std::string downloadPrefix;
    std::string fileInfoStoragePath;
    int bundleFormat;
};    
}
