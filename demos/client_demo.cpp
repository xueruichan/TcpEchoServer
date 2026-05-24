/*
struct sockaddr {
    unsigned short sa_family; // 2字节：地址族（告诉系统这是什么协议，比如 AF_INET）
    char sa_data[14];         // 14字节：地址数据（一坨纯二进制的数据，没有区分 IP 和端口）
};
*/
/*
struct sockaddr_in {
    short sin_family;           // 2字节：地址族 (必须填 AF_INET)
    unsigned short sin_port;    // 2字节：端口号 (比如 8080)
    struct in_addr sin_addr;    // 4字节：IP 地址 (结构体里面其实就是一个 32位整数)
    char sin_zero[8];           // 8字节：占位符/填充物 (全填 0)
};
*/
#include <iostream>
#include <unistd.h>  //close
#include <sys/socket.h> //socket,connect
#include <arpa/inet.h>  //htons,inet_addr
#include <netinet/in.h> //sockaddr_in
#include <string.h>     //strerror
#include <errno.h>     //errno
int main()
{
    int sockfd=socket(AF_INET,SOCK_STREAM,0);
    if(sockfd==-1)
    {
        std::cerr<<"socket创建失败:"<<strerror(errno)<<std::endl;
        return 1;
    }
    //创建一个类型为sockaddr_in名字为server_addr的结构体,并且进行初始化
    //结构体代表了一个“坐标”，用于装载ip和端口的容器
    struct sockaddr_in server_addr={}; 
    server_addr.sin_family=AF_INET;
    //htons() (端口号转换：主机字节序 -> 网络字节序)
    //内存是使用小端模式，而网络规定数据传输要使用大端,不能直接"=8080"，而是要转换
    server_addr.sin_port=htons(8080);
    //inet_addr:将ip地址的字符串转换为路由器或网卡寻址时的32位整数
    server_addr.sin_addr.s_addr=inet_addr("127.0.0.1");
    std::cout << "正在尝试连接服务器..." << std::endl;
    //底层完成TCP三次握手
    //sockaddr_in 是为了方便程序员“编写代码”，而 sockaddr 是为了方便操作系统“处理代码”。
    //int ret = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)); 将sockaddr_in类型的指针转换为sockaddr类型的指针
    //返回0成功，返回-1失败
    int ret=connect(sockfd,(struct sockaddr*) &server_addr,sizeof(server_addr));
    if(ret==-1)
    {
        std::cerr<<"连接失败:"<<strerror(errno)<<std::endl;
        return 1;
    }
    else
    {
        std::cout<<"连接成功"<<std::endl;
    }
    close(sockfd);
    return 0;
}
