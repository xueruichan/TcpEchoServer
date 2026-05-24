#include <iostream>
#include <sys/socket.h>  //send(),recv()
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>   //memset
#include <errno.h>
#include <unistd.h>

int main()
{
    //创建监听socket
    int listen_fd=socket(AF_INET,SOCK_STREAM,0);
    if(listen_fd==-1)
    {
        std::cerr<<"创建监听socket失败:"<<strerror(errno)<<std::endl;
        return 1;
    }

    //配置并绑定socket
    struct sockaddr_in server_addr={};
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(8080);
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
    int ret=bind(listen_fd,(struct sockaddr*) &server_addr,sizeof(server_addr));
    if(ret==-1)
    {
        std::cerr<<"绑定端口8080失败:"<<strerror(errno)<<std::endl;
        close(listen_fd);
        return 1;
    }

    //监听
    ret=listen(listen_fd,128);
    if(ret==-1)
    {
        std::cerr << "开启监听失败: " << strerror(errno) << std::endl;
        close(listen_fd);
        return 1;
    }

    //accept
    struct sockaddr_in client_addr={};
    socklen_t client_len=sizeof(client_addr);
    int client_fd=accept(listen_fd,(struct sockaddr*) &client_addr,&client_len);
    if(client_fd==-1)
    {
        std::cerr << "接收客户端连接失败: " << strerror(errno) << std::endl;
        close(listen_fd);
        return 1;
    }

    std::cout<<"客户端已连接,client_fd="<<client_fd<<std::endl;
    std::cout<<"客户端ip:"<<inet_ntoa(client_addr.sin_addr)<<std::endl;
    std::cout<<"客户端端口号:"<<ntohs(client_addr.sin_port)<<std::endl;

    //客户端收发
    //流程：客户端send->服务端recv->服务端send（返回信息）
    char buffer[1024];
    //使用死循环：1.保持通话（否则客户端发完一句话后程序直接打印并退出，客户再发送第二句话服务端已经关机了）2.数据大于缓冲区大小，分批接收
    while(true)
    {
        memset(buffer,0,sizeof(buffer));   //每次接收前清零保证打印安全,不写1024防御式编程
        //size_t是无符号，只能表示正数，无法表示负数来报警
        //sizeof(buffer)-1:安全防御，memset将缓冲区初始化为\0(表示结束符),所以要保留最后一个\0，否则如果没有结束符可能会发生越界
        //ssize_t recv(int sockfd, void *buf, size_t len, int flags);
        ssize_t bytes_read=recv(client_fd,buffer,sizeof(buffer)-1,0);
        if(bytes_read==0)
        {
            std::cout<<"客户端断开连接"<<std::endl;
            break;
        }
        else if(bytes_read<0)
        {
            std::cerr<<"接收数据发生网络异常"<<std::endl;
            break;
        }
        else
        {
            std::cout<<"收到数据 "<<bytes_read<<" 字节"<<std::endl;
            //通过再次调用send,服务端原封不动发回去(echo),发送长度是bytes_read而不是sizeof(buffer)
            //注：recv的len表示最大容量，而send的len表示精准发送的容量
            //ssize_t send(int sockfd, const void *buf, size_t len, int flags);
            ssize_t bytes_sent=send(client_fd,buffer,bytes_read,0);
            if(bytes_sent<0)
            {
                std::cerr<<"发送数据失败:"<<strerror(errno)<<std::endl;
                break;
            }
        }
    }

    close(listen_fd);
    close(client_fd);
    std::cout<<"服务器安全退出"<<std::endl;
    return 0;
}