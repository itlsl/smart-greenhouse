/********************************************
 *项目所有的文件名：main.cpp server.cpp server.h sqlite.cpp sqlite.h esp8266.txt esp32soil.txt
 *作者：SELSL
 *版本：v1.0
 *描述: 一个高性能居家服务器，能够接收esp8266和esp32soil通过TCP发送过来的温度、湿度、土壤湿度信息，并把接收到的信息保存到文本文档和数据库中
 *其他：无
 *论坛：🕔
 *日志：初版 v1.0 2025/10/12  SELSL创建
 ********************************************/
#include "server.h"

//服务端IP地址
string server_ip = "192.168.236.159";
//服务端端口
int server_port = 8080;
//服务端套接字标识符
int serverfd;
//服务端通信结构体
struct sockaddr_in server_addr;
//客户端数量
int client_count;

int main(int argc, const char * argv[])
{
    //功能:配置TCP网络基本信息
    server_config1(server_ip, server_port);

    //创建接受客户数据线程
    pthread_t server_accept;
    if(0 != pthread_create(&server_accept, NULL, thread_server_accept, NULL))
    {
        cout << "创建服务器接收线程失败" << endl;
        return EXIT_FAILURE;
    }

    //等待客户端数据线程退出
    if(0 != pthread_join(server_accept, NULL))
    {
        cout << "等待服务器接受线程失败" << endl;
        return EXIT_FAILURE;
    }

    return 0;

}
