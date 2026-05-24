/*
client_demo和server_demo它们是独立的两个进程

运行server_demo，它执行到 accept，因为没人连它，它进入睡眠。

此时运行 client_demo，它执行了 connect。

client_demo 的 connect 在底层让你的网卡发送了一个 TCP 握手信号。

server_demo 所在的操作系统收到了这个信号，立刻把睡着的 server_demo 唤醒，accept 吐出数据，程序继续往下走。
结论：它们通过操作系统内核和网络协议栈，在暗中完成了跨程序的“叫醒服务”。
*/


#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <string.h>
#include <arpa/inet.h>         //inet_ntoa 和 ntohs

int main()
{
    //1.创建监听socket
    int listen_fd=socket(AF_INET,SOCK_STREAM,0);
    if(listen_fd==-1)
    {
        std::cerr<<"创建监听socket失败:"<<strerror(errno)<<std::endl;
        return 1;
    }
    std::cout << "[1] 监听 Socket 创建成功,listen_fd = " << listen_fd << std::endl;

    //2.配置服务器并绑定
    //初始化
    struct sockaddr_in server_addr={};
    //配置
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(8080);
    //INADDR_ANY->0.0.0.0
    //htonl(long)：转32位整数，主机字节序的0转成网络字节序的0
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    //绑定
    //服务端必须bind固定端口号，这样客户端才能访问
    //int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);  返回值：0成功，-1失败，errno
    int ret=bind(listen_fd,(struct sockaddr*) &server_addr,sizeof(server_addr));
    if(ret==-1)
    {
        std::cerr<<"绑定端口 8080 失败: " << strerror(errno) << std::endl;
        close(listen_fd);
        return 1;
    }
    std::cout << "[2] 成功绑定到端口 8080" << std::endl;

    //3.监听
    //int listen(int sockfd, int backlog);   返回值：0成功，-1失败，errno
    //只有服务端才需要开启监听：所有刚被 socket() 创建出来的套接字，默认都是“主动 (Active)”模式的，listen：确地告诉操作系统内核：将这个套接字转换为“被动 (Passive)”模式，专门用于接受外来连接。
    ret=listen(listen_fd,128);
    if (ret == -1)
    {
        std::cerr << "开启监听失败: " << strerror(errno) << std::endl;
        close(listen_fd);
        return 1;
    }
    std::cout << "[3] 服务器已开启监听，正在等待客户端到来 (程序将在此阻塞)...\n" << std::endl;

    //4.int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
    //accept:!!!返回一个新的文件描述符,对应具体接收到的客户端。为了实现多线程的高并发
    //准备一个空的结构体来接收连接进来的客户端信息
    //accept阻塞等待，只有客户端的connect触发底层网络包发送，才将accept唤醒
    //与线程池wait一样，底层都是线程调度机制。线程池wait是在等互斥锁和条件满足；accept是在等待网卡硬件中断和内核网络协议栈的信息
    struct sockaddr_in client_addr={};
    socklen_t client_len=sizeof(client_addr);
    //accept()：如果内核的连接队列为空（即目前没有任何客户端来连接），accept() 会导致当前线程挂起（阻塞），代码将停留在这一行，此时线程不消耗 CPU 周期。
    //程序运行到这里会“卡住”，直到有客户端完成三次握手
    //与connect的参数列表区别在于第三个参数，accept是指针传递：accept会返回两个值，一个是描述符，一个是数据包大小，并返回到client_len(因为不一定每次都是ipv4的16字节)里面，所以要使用指针
    //也就是说client_len的值会随着accept的调用成功而修改，所以要传指针  
    //connect传值是因为它是客户端->服务端，关于服务端的所有都是固定的（因为只有一个），而accept传指针是因为客户端有n个是不确定的所以需要返回具体的不同的客户端的信息
    int client_fd=accept(listen_fd, (struct sockaddr*) &client_addr,&client_len);
    if (client_fd == -1)
    {
        std::cerr << "接收客户端连接失败: " << strerror(errno) << std::endl;
        close(listen_fd);
        return 1;
    }
    std::cout << "========================================" << std::endl;
    std::cout << "成功接受了一个客户端连接！" << std::endl;
    std::cout << ">> 分配的专属通信 client_fd = " << client_fd << std::endl;

    //解析client_adr
    //inet_ntoa:参数设计要求传入struct in_addr 这个内层结构体本身，而不是里面的 uint32_t 整数
    std::cout<<">>客户端ip:"<<inet_ntoa(client_addr.sin_addr)<<std::endl;
    std::cout<<">>客户端端口号:"<<ntohs(client_addr.sin_port)<<std::endl;
    std::cout << "========================================\n" << std::endl;

    close(client_fd);  
    close(listen_fd);
    std::cout << "连接已关闭，服务器程序安全退出。" << std::endl;
    return 0;  
}