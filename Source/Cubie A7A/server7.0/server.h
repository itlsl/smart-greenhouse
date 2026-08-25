#ifndef __SERVER_H__
#define __SERVER_H__

#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <sqlite3.h>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <unistd.h>
#include <pthread.h>

using namespace std;

//服务端套接字标识符
extern int serverfd;
//服务端IP
extern string server_ip;
//服务端端口
extern int server_port;
//服务端通信结构体
extern struct sockaddr_in server_addr;
//接收数据
extern char buffer[100];
//文件标识符
extern int textfd;
//客户端数量
extern int client_count;
//接收esp8266客户端数据的互斥锁
extern pthread_mutex_t rcve_lock_esp8266;
//接收esp32siol客户端数据的互斥锁
extern pthread_mutex_t rcve_lock_esp32siol;

extern int *client[2];

extern bool esp8266;

extern bool esp32soil;

//功能:配置TCP网络基本信息
//参数：server_ip: 服务端IP，server_port: 服务端端口号
//返回值：成功返回1, 失败返回0
int server_config1(string server_ip, int server_port);

//功能：接受客户端线程函数
//参数：arg：线程数据传输参数
//返回值：NULL
void *thread_server_accept(void *arg);

//功能：服务端处理客户端线程函数
//参数：arg：线程数据传输参数
//返回值：NULL
void *thread_server_process(void *arg);

//功能：服务端处理客户端线程函数
//参数：arg：线程数据传输参数
//返回值：NULL
void *thread_server_process2(void *arg);

void *thread_server_send(void *arg);
#endif
