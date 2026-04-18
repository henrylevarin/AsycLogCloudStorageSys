#pragma once
#include "DataManager.h"
#include <sys/queue.h>
#include <event.h>
#include <evhttp.h>
#include <event2/http.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <regex>
#include "../../include/base64.h"
#include "../../Log/LoggerManager.h"
#include "../../Log/LogMicro.h"
class Service{
public:
    Service(){
        ip = ServerUtility::ServerConfigData::getInstance().ip;
        port = ServerUtility::ServerConfigData::getInstance().port;
        downloadPrefix = ServerUtility::ServerConfigData::getInstance().downloadPrefix;
        logger = LoggerManager::GetInstance().GetLogger("ljw");
    }
    bool run(){
        event_base* base = event_base_new();
        if(base ==  NULL){
            return false;
        }
        evhttp* httpd = evhttp_new(base);
        std::cout<<"port:"<<port<<std::endl;
        if(evhttp_bind_socket(httpd,"0.0.0.0",port)){
            //std::cerr<<"绑定端口失败"<<std::endl;
            return false;
        }
        evhttp_set_gencb(httpd,handler,NULL);
        if(base){
            logger->WARN("开启事件循环");
            event_base_dispatch(base);
        }
        if(httpd){
            logger->WARN("释放http");
            evhttp_free(httpd);
        }
        if(base){
            logger->WARN("释放base");
            event_base_free(base);
        }
        return true;
    }

private:
    static void handler(struct evhttp_request* req, void* arg){
        std::string path = evhttp_uri_get_path(evhttp_request_get_evhttp_uri(req));
        path = ServerUtility::FileUtil::urlDecode(path);
        if(path.find("/download/")!=std::string::npos){
            download(req,arg);
        }else if(path.find("/upload")!=std::string::npos){
            upload(req,arg);
        }else if(path == "/"){
            showList(req,arg);
        }else{
            evhttp_send_reply(req,HTTP_NOTFOUND,"Not Found",NULL);
        }
    }
    static void download(struct evhttp_request* req, void* arg){
        std::string path = evhttp_uri_get_path(evhttp_request_get_evhttp_uri(req));
        path = ServerUtility::FileUtil::urlDecode(path);
        StorageInfo info;
        DataManager::getInstance().getFileInfoByUrl(path,info);
        std::string downloadPath = info.fileStoragePath;
        std::string lowStorageDir = ServerUtility::ServerConfigData::getInstance().lowStorageDir;
        std::string deepStorageDir = ServerUtility::ServerConfigData::getInstance().deepStorageDir;
        //深度存储的文件，先解压，再发送
        if(info.fileStoragePath.find(deepStorageDir)!=std::string::npos){
            downloadPath = lowStorageDir + ServerUtility::FileUtil::getLastName(downloadPath);
            ServerUtility::FileUtil::createDirectory(lowStorageDir);
            ServerUtility::FileUtil::uncompress(info.fileStoragePath,downloadPath);
            if(!ServerUtility::FileUtil::exists(downloadPath)){
                evhttp_send_reply(req,HTTP_INTERNAL,"server error",NULL);
                return;
            }
        }
        if(!ServerUtility::FileUtil::exists(downloadPath)&&info.fileStoragePath.find("low_storage")!=std::string::npos){
            evhttp_send_reply(req,HTTP_BADREQUEST,"file not exist",NULL);
            return;
        }
        //确认文件是否需要断点续传并且续传有效
        bool retrans = false;
        std::string oldEtag;
        auto ifRange = evhttp_find_header(req->input_headers,"If_Range");
        if(ifRange != NULL){
            oldEtag = ifRange;
            //客户端文件标识与服务器文件标识相同，则可以续传
            if(oldEtag == getETag(info)){
                retrans = true;
            }
        }
        if(!ServerUtility::FileUtil::exists(downloadPath)){
            downloadPath+="not exsists";
            evhttp_send_reply(req,HTTP_NOTFOUND,downloadPath.c_str(),NULL);
            return;
        }
        evbuffer* buf = evhttp_request_get_output_buffer(req);
        int fd = open(downloadPath.c_str(),O_RDONLY);
        if(fd == -1){
            evhttp_send_reply(req,HTTP_INTERNAL,strerror(errno),NULL);
            return;
        }
        if(evbuffer_add_file(buf,fd,0,ServerUtility::FileUtil::FileSize(downloadPath))==-1){
            evhttp_send_reply(req,HTTP_INTERNAL,strerror(errno),NULL);
            return;
        }
        evhttp_add_header(req->output_headers,"Accept-Ranges","bytes");
        evhttp_add_header(req->output_headers,"ETag",getETag(info).c_str());
        evhttp_add_header(req->output_headers,"Content-Type","application/octet-stream");
        if(!retrans){
            evhttp_send_reply(req,HTTP_OK,"Success",NULL);
        }else{
            evhttp_send_reply(req,206,"breakpoint continuous transmission",NULL);
        }
        //删除服务器上的解压文件
        if(downloadPath!=info.fileStoragePath){
            remove(downloadPath.c_str());
        }
    }
    static void upload(struct evhttp_request* req, void* arg){
        //获取body
        struct evbuffer* buf = evhttp_request_get_input_buffer(req);
        if(buf == NULL){
            return;
        }
        size_t len = evbuffer_get_length(buf);
        std::cout<<len<<std::endl;
        if(0 == len){
            evhttp_send_reply(req,HTTP_BADREQUEST,"file empty",NULL);
        }
        std::string content(len,'0');
        if(evbuffer_copyout(buf,(void*)content.c_str(),len) == -1){
            evhttp_send_reply(req,HTTP_INTERNAL,"Failed to read body",NULL);
            return;
        }
        //文件名
        std::string fileName = evhttp_find_header(req->input_headers,"FileName");
        //解码文件名
        fileName = base64_decode(fileName);
        std::string storageType = evhttp_find_header(req->input_headers,"StorageType");
        std::string storagePath;
        if(storageType == "low"){
            storagePath = ServerUtility::ServerConfigData::getInstance().lowStorageDir;
        }else if(storageType == "deep"){
            storagePath = ServerUtility::ServerConfigData::getInstance().deepStorageDir;
        }else{
            evhttp_send_reply(req,HTTP_BADREQUEST,"Unkown storage Type",NULL);
            return;
        }
        if(!ServerUtility::FileUtil::exists(storagePath)){
            ServerUtility::FileUtil::createDirectory(storagePath);
        }
        storagePath+=fileName;
        if(storagePath.find("low_storage")!=std::string::npos){
            if(!ServerUtility::FileUtil::setContent(storagePath,content.c_str(),len)){
                evhttp_send_reply(req,HTTP_INTERNAL,"Server error",NULL);
                return;
            }
        }else if(storagePath.find("deep_storage")!=std::string::npos){
            if(!ServerUtility::FileUtil::compress(storagePath,content,
                ServerUtility::ServerConfigData::getInstance().bundleFormat)){
                    evhttp_send_reply(req,HTTP_INTERNAL,"Server error",NULL);
                    return;
                }
        }
        StorageInfo info(storagePath);
        DataManager::getInstance().insertIntoMap(info);
        evhttp_send_reply(req,HTTP_OK,"Success",NULL);
    }
    static std::string formatSize(uint64_t bytes){
        const char* units[]={"B","KB","MB","GB"};
        int index = 0;
        double size = bytes;
        while(size>=1024&&index<3){
            size/=1024;
            index++;
        }
        std::stringstream ss;
        ss<<std::fixed<<std::setprecision(2)<<size<<" "<<units[index];
        return ss.str();
    }
    static std::string timeToStr(time_t time){
        std::string temp = std::ctime(&time);
        return temp;
    }
    static std::string generateFileList(const std::vector<StorageInfo>& infos){
        std::stringstream ss;
        ss<<"<div class='file-list'><h3>已上传文件</h3>";
        for(const auto& info:infos){
            std::string fileName = ServerUtility::FileUtil::getLastName(info.fileStoragePath);
            std::string storageType = "low";
            if(info.fileStoragePath.find("deep")!=std::string::npos){
                storageType = "deep";
            }
            ss << "<div class='file-item'>"
            << "<div class='file-info'>"
            << "<span>📄" << fileName << "</span>"
            << "<span class='file-type'>"
            << (storageType == "deep" ? "深度存储" : "普通存储")
            << "</span>"
            << "<span>" << formatSize(info.fsize) << "</span>"
            << "<span>" << timeToStr(info.mtime) << "</span>"
            << "</div>"
            << "<button onclick=\"window.location='" << info.url << "'\">⬇️ 下载</button>"
            << "</div>";
        }
        return ss.str();
    }
    static void showList(struct evhttp_request* req, void* arg){
        std::vector<StorageInfo> infos;
        DataManager::getInstance().getAllFileInfo(infos);
        std::ifstream templateFile("./index.html");
        int size = ServerUtility::FileUtil::FileSize("./index.html");
        std::string content(size,'0');
        templateFile.read(&content[0],size);
        content = std::regex_replace(content,
                                            std::regex("\\{\\{FILE_LIST\\}\\}"),
                                            generateFileList(infos));
        content = std::regex_replace(content,
                                std::regex("\\{\\{BACKEND_URL\\}\\}"),
        "http://"+ServerUtility::ServerConfigData::getInstance().ip+":"+
        std::to_string(ServerUtility::ServerConfigData::getInstance().port));
        struct evbuffer* buf = evhttp_request_get_output_buffer(req);
        evbuffer_add(buf,content.c_str(),content.size());
        evhttp_add_header(req->output_headers,
                        "Content-Type","text/html;charset=utf-8");
        evhttp_send_reply(req,HTTP_OK,NULL,NULL);
    }
    static std::string getETag(const StorageInfo& info){
        std::string etag = ServerUtility::FileUtil::getLastName(info.fileStoragePath);
        etag+="-";
        etag+=std::to_string(ServerUtility::FileUtil::FileSize(info.fileStoragePath));
        etag+="-";
        etag+=std::to_string(ServerUtility::FileUtil::lastModifyTime(info.fileStoragePath));
        return etag;
    }
private:
    std::string ip;
    std::uint16_t port;
    std::string downloadPrefix;
    AsyncLogger::ptr logger;
};