#pragma once
#include <iostream>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "LogUtility.h"
void startBackup(const std::string& message){
    int sock = socket(AF_INET,SOCK_STREAM,0);
    if(sock<0){
        std::cout<<__FILE__<<__LINE__<<"socket error"<<std::endl;
    }
    struct sockaddr_in server;
    memset(&server,0,sizeof(server));
    LogUtility::LogConfigData& jsonData = LogUtility::LogConfigData::getJsonData();
    std::cout<<__FILE__<<__LINE__<<"backup server ip:"<<jsonData.backEndIp<<" port:"<<jsonData.backEndPort<<std::endl;
    server.sin_family = AF_INET;
    server.sin_port = htons(jsonData.backEndPort);
    inet_aton(jsonData.backEndIp.c_str(),&(server.sin_addr));
    int cnt = 5;
    while(-1 == connect(sock,(struct sockaddr *)&server,sizeof(server))){
        std::cout<<"reconnecting("<<cnt--<<")......"<<std::endl;
        if(cnt <=0){
            std::cout<<__FILE__<<__LINE__<<"connect error"<<std::endl;
            close(sock);
            return;
        }
    }
    char buffer[1024];
    if(-1 == write(sock,message.c_str(),message.size())){
        std::cout << __FILE__ << __LINE__ << "send to server error" << std::endl;
    }
    close(sock);
}