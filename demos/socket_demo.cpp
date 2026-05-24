#include <iostream>
#include <sys/socket.h>    //包含socket
#include <errno.h>
#include <string.h>
#include <unistd.h>
int main()
{   
    //int socket(int domain, int type, int protocol);
    int sockfd=socket(AF_INET,SOCK_STREAM,0);
    if(sockfd==-1)
    {
        //cout:1.需要先进入缓冲区再输出到屏幕，遇到内存错误进入缓冲区后可能都无法打印到屏幕就程序崩溃了
        //cerr:直接无缓冲强制输出到屏幕，错误提示都用cerr
        std::cerr<<"error:"<<strerror(errno)<<std::endl;
        return 1;
    }
    std::cout<<"sockfd:"<<sockfd<<std::endl;
    close(sockfd);
    return 0;
}