#pragma once

#include "ThreadPool.h"
#include "AsyncLogger.h"

class TcpServer
{
public:
    //构造函数并提供端口号
    TcpServer(int port);
    //析构函数
    ~TcpServer();
    //启动函数
    bool start();
private:
    //服务器的监听描述符
    int server_fd;
    //服务器的端口
    int port;
    //处理已连接的客户端
    void handle_client(int client_fd);
    //引入线程池和异步日志系统
    //类在头文件中不需要传参（与函数不同），头文件只是申明，仅仅告诉编译器留出这个类的大小  
    ThreadPool thread_pool;
    AsyncLogger logger;
};