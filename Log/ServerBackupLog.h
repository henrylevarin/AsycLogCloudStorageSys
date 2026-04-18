#pragma once
#include <iostream>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <cstdlib>
#include <pthread.h>
#include <mutex>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <functional>
using func_t = std::function<void(const std::string &)>;
const int backlog = 32;

class TcpServer;
class ClientData{
public:
    ClientData(int sock_,std::string ip_,uint16_t port_,TcpServer* server_):
        sock(sock_),
        ip(ip_),
        port(port_),
        server(server_)
    {

    }
public:
    int sock;
    std::string ip;
    uint16_t port;
    TcpServer* server;
};

class TcpServer{
public:
    TcpServer(uint16_t port_, func_t func_):
        port(port_),
        func(func_)
    {
        
    }
    void initService(){
        listenSock = socket(AF_INET,SOCK_STREAM,0);
        if(listenSock == -1){
            std::cout << __FILE__ << __LINE__ <<"create socket error"<< std::endl;
        }
        struct sockaddr_in local;
        local.sin_family = AF_INET;
        local.sin_port = htons(port);
        local.sin_addr.s_addr = htonl(INADDR_ANY);
        if(bind(listenSock,(struct sockaddr*)&local,sizeof(local))<0){
            std::cout << __FILE__ << __LINE__ << "bind socket error"<< std::endl;
        }
        if (listen(listenSock, backlog) < 0) {
            std::cout << __FILE__ << __LINE__ <<  "listen error"<< strerror(errno)<< std::endl;
        }
    }
    static void *threadRoutine(void *args)
    {
        pthread_detach(pthread_self()); // 防止在start_service处阻塞

        ClientData *td = static_cast<ClientData *>(args);
        std::string client_info = td->ip + ":" + std::to_string(td->port);
        td->server->service(td->sock,move(client_info));
        close(td->sock);
        delete td;
        return nullptr;
    }
    void service(int sock,const std::string&& client_info)
    {
        char buf[1024];

        int r_ret = read(sock, buf, sizeof(buf));
        if(r_ret ==-1){
            std::cout << __FILE__ << __LINE__ <<"read error"<< strerror(errno)<< std::endl;
            perror("NULL");
        }else if(r_ret > 0){
            buf[r_ret] = 0;
            std::string tmp = buf;
            func(client_info+tmp); // 进行回调
        }
    }
    void startService(){
        while (true)
        {
            struct sockaddr_in client_addr;
            socklen_t client_addrlen = sizeof(client_addr);
            int connfd = accept(listenSock, (struct sockaddr *)&client_addr, &client_addrlen);
            if (connfd < 0){
                std::cout << __FILE__ << __LINE__ << "accept error"<< std::endl;
                continue;
            }
            // 获取client端信息
            std::string client_ip = inet_ntoa(client_addr.sin_addr); // 网络序列转字符串
            uint16_t client_port = ntohs(client_addr.sin_port);
            // 多个线程提供服务
            // 传入线程数据类型来访问threadRoutine，因为该函数是static的，所以内部传入了data类型存了tcpserver类型
            pthread_t tid;
            ClientData *td = new ClientData(connfd, client_ip, client_port, this);
            pthread_create(&tid, nullptr, threadRoutine, td);
        }
    }
private:
    int listenSock;
    uint16_t port;
    func_t func;
};