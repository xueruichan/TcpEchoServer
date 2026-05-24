#include <iostream>
#include <sys/socket.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <thread>

#include "TcpServer.h"
//初始化列表进行初始化,注：初始化顺序要和头文件定义顺序相同，否则会warning
TcpServer::TcpServer(int port)
    : server_fd(-1),
    port(port),
    thread_pool(8),
    logger("logs/server_log.txt")  
{

}

TcpServer::~TcpServer()
{
    if(server_fd!=-1)
    {
        close(server_fd);
        logger.info("TcpServer对象被销毁,监听Socket已自动关闭。");
    }
}

bool TcpServer::start()
{
    //创建监听socket
    server_fd=socket(AF_INET,SOCK_STREAM,0);
    if(server_fd==-1)
    {
        //"xxxxx"是char*，strerror是char*，两个指针不能相加
        //强转的原因：
        //一旦加号 + 的其中一边是 std::string 对象，C++ 就会触发运算符重载机制。它会自动把前面的 const char* 也吸纳进来，完美拼接成一个全新的长字符串。
        logger.error("创建监听socket失败:"+std::string(strerror(errno)));
        return false;
    }

    //配置服务器
    struct sockaddr_in server_addr={};
    server_addr.sin_family=AF_INET;
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    server_addr.sin_port=htons(this->port);

    //绑定端口
    int ret=bind(server_fd,(struct sockaddr*) &server_addr,sizeof(server_addr));
    if(ret==-1)
    {
        logger.error("绑定端口失败:"+std::string (strerror(errno)));
        //手动清理fd和状态复位
        close(server_fd);
        server_fd=-1;
        return false;
    }

    //开启监听
    ret=listen(server_fd,128);
    if(ret==-1)
    {
        logger.error("开启监听失败:"+std::string(strerror(errno)));
        close(server_fd);
        server_fd=-1;
        return false;
    }

    logger.info("多线程(线程池)并发服务器启动完毕");
    logger.info("正在阻塞等待客户端连接...");  


    //死循环：保证主线程不退出，主线程退出会导致进程销毁，后台detach线程也会死，detach只适用于主线程长时间运行的程序
    while(true)
    {
        //创建结构体接收
        struct sockaddr_in client_addr={};
        socklen_t client_len=sizeof(client_addr);

        int client_fd=accept(server_fd,(struct sockaddr*) &client_addr,&client_len);
        if(client_fd == -1)
        {
            logger.error("接收客户端连接失败:"+std::string(strerror(errno)));
            //注：不能return或break，一个客户端连接失败继续等之后的客户端连接
            continue;
        }
        thread_pool.submit([this,client_fd]()
        {
            this->handle_client(client_fd);
        });

    }
    return true;
}

void TcpServer::handle_client(int client_fd)
{
    char buffer[1024];
    //客户端建立连接时的日志
    logger.info("客户端连接建立成功");
    
    //子线程在此死循环中专门为这个 client_fd 提供回显服务
    while(true)
    {
        //初始化缓冲区
        memset(buffer,0,sizeof(buffer));
        ssize_t bytes_read=recv(client_fd,buffer,sizeof(buffer)-1,0);
        if(bytes_read==0)
        {
            logger.info("客户端断开连接");
            break;
        }
        else if(bytes_read<0)
        {
            logger.error("服务端接收数据发生异常:"+std::string(strerror(errno)));
            break;
        }
        else
        {
            logger.info("服务端接收到数据:"+std::string(buffer));
            //将接收到的数据发回给服务端
            ssize_t bytes_sent=send(client_fd,buffer,bytes_read,0);
            if(bytes_sent<0)
            {
                logger.error("服务端发送数据失败:"+std::string(strerror(errno)));
                break;
            }
        }
    }

    close(client_fd);
}