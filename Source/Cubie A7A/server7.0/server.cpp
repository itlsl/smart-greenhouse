#include "server.h"
#include "sqlite.h"

//用于存储第一次接收到的客户端数据
char buffer[100];
//接收esp8266客户端数据的互斥锁
pthread_mutex_t rcve_lock_esp8266;
//接收esp32siol客户端数据的互斥锁
pthread_mutex_t rcve_lock_esp32siol;
//数据库指针
sqlite3 *db;
//数据存储的数据结构
sql_data data;
//数据库插入数据的条件变量
pthread_cond_t sql_cond;
//数据库插入数据的互斥锁
pthread_mutex_t sql_mut;

bool esp8266 = false;

bool esp32soil = false;

int *client[2];

//功能:配置TCP网络基本信息
//参数：server_ip: 服务端IP，server_port: 服务端端口号
//返回值：成功返回1, 失败返回0
int server_config1(string server_ip, int server_port)
{
    //创建流式套接字, 使用IPv4
    serverfd = socket(AF_INET, SOCK_STREAM, 0);
    if(serverfd < 0)
    {
        cout << "套接字创建失败" << endl;
        return -1;
    }

    //配置通信结构体
    server_addr.sin_family = AF_INET;
    //端口为8080
    server_addr.sin_port = htons(server_port);
    //IP为192.168.236.159
    if(inet_aton(server_ip.data(), &server_addr.sin_addr) == 0)
    {
        cout << "通信结构体配置有问题" << endl;
        return -1;
    }

    //绑定套接字
    if(bind(serverfd, (struct sockaddr *)&server_addr, sizeof(server_addr)))
    {
        cout << "绑定通行结构体失败" << endl;
        return -1;
    }

    //设置为监听模式, 这里可以监听10个客户端
    if(listen(serverfd, 10) < 0)
    {
        cout << "监听客户端连接失败" << endl;
        return -1;
    }

    //初始化数据库插入数据的条件变量
    pthread_cond_init(&sql_cond, NULL);
    //初始化数据库插入数据的互斥锁
    if(pthread_mutex_init(&sql_mut, NULL) != 0)
    {
        cout << "sqlite互斥锁初始化失败" << endl;
        return -1;
    }

    //创建数据库和数据库表单
    sqlite_create_table(&db, "data.db");

    //创建插入数据库线程
    pthread_t server_sqlite;
    if(0 != pthread_create(&server_sqlite, NULL, thread_sqlite, NULL))
    {
        cout << "创建sqlite数据库处理线程失败" << endl;
    }
    //线程终止时能够自动释放资源
    pthread_detach(server_sqlite); 

    return 0;
}

//功能：接受客户端线程函数
//参数：arg：线程数据传输参数
//返回值：无
void *thread_server_accept(void *arg)
{
    //初始化esp8266接收客户端的互斥锁
    pthread_mutex_init(&rcve_lock_esp8266, NULL);

    //初始化esp32soil接收客户端的互斥锁
    pthread_mutex_init(&rcve_lock_esp32siol, NULL);
    while(1)
    {
        //客户端结构体
        struct sockaddr_in client_addr;
         socklen_t client_len = sizeof(client_addr);

         //接受客户端
        int *clientfd = (int *)malloc(sizeof(int));
        
        *clientfd = accept(serverfd, (struct sockaddr *)&(client_addr), &client_len);
        //接收失败或没有客户端请求
        if(-1 == *clientfd)
        {
            //没有客户请求
            if(errno == EAGAIN || errno == EWOULDBLOCK)
            {
                cout << "等待客户端连接" << endl;
                sleep(3);
                continue;
            }
            //接收失败
            else
            {
                cout << "接受连接失败" << endl;
                break;
            }
        }
        //接收成功
        else
        {
            //获得客户端IP数据
            char client_ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, INET_ADDRSTRLEN);
            
            //客户端数量加一
            client_count++;
            cout << "成功连接第 " << client_count << " 客户端" << endl;
            cout << "客户端IP：" << string(client_ip) << endl;

            //接收客户端发来的第一个标志数据
            memset(buffer, 0, sizeof(buffer));
            int bytes_received = recv(*clientfd, buffer, sizeof(buffer), 0);
            if(bytes_received < 0)
            {
                cout << "接收数据失败" << endl;
            }
            string message = "已经成功接收到客户端的数据: " +  string(buffer);
            cout << message << endl;

            pthread_t server_process_esp32soil;
            pthread_t server_process_esp8266;
            //ESP8266客户端的处理过程
            if(0 == strcmp(buffer, "ESP8266"))
            {
                client[0] = clientfd;
                //服务端创建接收ESP8266客户端数据线程
                if(0 != pthread_create(&server_process_esp8266, NULL, thread_server_process, clientfd))
                {
                    cout << "创建ESP8266处理线程失败" << endl;
                }
                esp8266 = true;
            }
            //ESP32SOIL客户端处理过程
            if(0 == strcmp(buffer, "ESP32SOIL"))
            {
                client[1] = clientfd;
                //创建ESP32SOIL客户端处理线程
                if(0 != pthread_create(&server_process_esp32soil, NULL, thread_server_process2, clientfd))
                {
                    cout << "创建ESP32SOIL处理线程失败" << endl;
                }
                esp32soil = true;
            }
            if(esp8266 && esp32soil)
            {
                pthread_t server_send;
                if(0 != pthread_create(&server_send, NULL, thread_server_send, (void *)client))
                {
                    cout << "创建ESP32SOIL处理线程失败" << endl;
                }
            }
            //线程终止时能够自动释放资源
            pthread_detach(server_process_esp8266);   
            pthread_detach(server_process_esp32soil); 
        }
        
    }
    return 0;
}

//功能：服务端处理客户端线程函数
//参数：arg：线程数据传输参数
//返回值：无
void *thread_server_process(void *arg)
{
    //处理线程所传数据
    int clientfd = *(int *)arg;
    char buffer2[100];

    string message;
    //循环接收和处理客户端数据
    while(1)
    {
        //接收客户端数据
        memset(buffer2, 0, sizeof(buffer2));

        //获得本地时间
        auto now = chrono::system_clock::now();
        time_t time = chrono::system_clock::to_time_t(now);
        tm *local_time = localtime(&time);
        stringstream ss;
        ss << put_time(local_time, "%Y-%m-%d %H:%M:%S");
        string time_date =ss.str();

        //加锁并接收esp8266客户端发来的数据
        pthread_mutex_lock(&rcve_lock_esp8266);
        int bytes_received = recv(clientfd, buffer2, sizeof(buffer2), 0);
        if(bytes_received < 0)
        {
            cout << "接收esp8266数据失败" << endl;
            pthread_mutex_unlock(&rcve_lock_esp8266);
        }
        //解锁
        pthread_mutex_unlock(&rcve_lock_esp8266);

        //处理输出客户端数据
        message = "时间: " + string(time_date) + " 接收到ESP8266客户端的数据: " +  string(buffer2);
        //cout << message << endl;
        
        message += "\n";
        //以读写追加的方式打开文件
        int textfd = open("esp8266.txt", O_WRONLY | O_APPEND, 0664);
        if(-1 == textfd)
        {
            cout << "esp8266.txt存储文件没有打开成功" << endl;
        }
        //向文件中写从ESP8266终端采集到的数据
        if(-1 == write(textfd, message.data(), strlen(message.data())))
        {
            cout << "esp8266数据存储到文件失败" << endl;
        }
        //关闭文件
        close(textfd);

        //cout << buffer2 << endl;
        //提取出采集到的温湿度数据值
        float humidity, temperature;
        int result = sscanf(buffer2, "湿度:%f%% 温度:%f度", &humidity, &temperature);
        if(2 == result)
        {
            //cout << "湿度：" << humidity << endl;
            //cout << "温度：" << temperature << endl;
        }
        else
        {
            cout << "转换失败" << endl;
        }
        
        //将时间、温度、空气湿度保存在结构体中
        data.time_date = string(time_date);
        data.temperature = temperature;
        data.humidity = humidity;
    }
}

//功能：服务端处理客户端线程函数
//参数：arg：线程数据传输参数
//返回值：无
void *thread_server_process2(void *arg)
{
    //处理线程所传数据
    int clientfd = *(int *)arg;
    char buffer2[100];
    string message;
    
    //循环接收和处理客户端数据
    while(1)
    {
         //获得本地时间
        auto now = chrono::system_clock::now();
        time_t time = chrono::system_clock::to_time_t(now);
        tm *local_time = localtime(&time);
        stringstream ss;
        ss << put_time(local_time, "%Y-%m-%d %H:%M:%S");
        string time_date =ss.str();

        //接收客户端数据
        memset(buffer2, 0, sizeof(buffer2));

        //加锁并接收esp32siol的客户端数据
        pthread_mutex_lock(&rcve_lock_esp32siol);
        int bytes_received = recv(clientfd, buffer2, sizeof(buffer2), 0);
        if(bytes_received < 0)
        {
            cout << "接收数据失败" << endl;
            pthread_mutex_unlock(&rcve_lock_esp32siol);
        }
        //解锁
        pthread_mutex_unlock(&rcve_lock_esp32siol);
       
        //处理输出客户端数据
        message = "时间: " + string(time_date) + " 接收到ESP32SOIL客户端的数据: " +  string(buffer2);
        //cout << message << endl;

        //message += "\n";
        //以读写追加的方式打开文件
        int textfd = open("esp32soil.txt", O_WRONLY | O_APPEND, 0664);
        if(-1 == textfd)
        {
            cout << "存储文件esp32soil.txt没有打开成功" << endl;
        }   
        //向文件中写从ESP8266终端采集到的数据
        if(-1 == write(textfd, message.data(), strlen(message.data())))
        {
            cout << "esp32soil数据存储到文件失败" << endl;
        }
        //关闭文件
        close(textfd);

        //解析出收到的土壤湿度数据
        float soil;
        int result = sscanf(buffer2, "现在土壤湿度占比: %f %%", &soil);
        if(1 == result)
        {
            //cout << "土壤湿度：" << soil << endl;
        }
        else
        {
            cout << "转换失败" << endl;
        }
        //将土壤湿度数据保存到结构体中
        data.soil = to_string(soil);

        //向数据库存储线程传达条件
        pthread_cond_signal(&sql_cond);
    }
}

void *thread_server_send(void *arg)
{
    int **array = (int**)arg;
    int esp8266 = *((int *)array[0]);
    int esp32soil = *((int *)array[1]);
    while(1)
    {
        string str;
        cout << "这是服务的终端" << endl;
        cout << "请输入您想控制的硬件终端" << endl;
        cout << "输入'esp8266'或'esp32soil'" << endl;
        cin >> str;
        if("esp8266" == str)
        {
            while(1)
            {
                system("clear");
                string state;
                cout << "这是esp8266终端设别" << endl;
                cout << "请输入操作：" << endl;
                cout << "1表示打开继电器" << endl;
                cout << "0表示关闭继电器" << endl;
                cout << "q表示退出esp8266终端" << endl;
                cin >> state;
                if("1" != state && "0" != state &&  "q" != state)
                {
                    cout << "您输入有问题，请重新输入" <<endl;
                    continue;
                }

                int send_length = send(esp8266, state.data(), sizeof(state.data()), 0);
                if(-1 == send_length)
                {
                    cout << "发送失败" << endl;
                }
                if("1" == state)
                {
                    cout << "已经成功执行打开操作" << endl;
                }
                else if("0" == state)
                {
                    cout << "已经成功执行关闭操作" << endl;
                }
                else
                {
                    cout << "已经推出esp8266终端" << endl;
                    break;
                }
            }
            
        }
        else if("esp32soil" == str)
        {
            while(1)
            {
                system("clear");
                string state;
                cout << "这是esp32soil终端设别" << endl;
                cout << "请输入操作：" << endl;
                cout << "1表示打开继电器" << endl;
                cout << "0表示关闭继电器" << endl;
                cout << "q表示退出esp32soil终端" << endl;
                cin >> state;
                if("1" != state && "0" != state &&  "q" != state)
                {
                    cout << "您输入有问题，请重新输入" <<endl;
                    continue;
                }

                int send_length = send(esp32soil, state.data(), sizeof(state.data()), 0);
                if(-1 == send_length)
                {
                    cout << "发送失败" << endl;
                }
                if("1" == state)
                {
                    cout << "已经成功执行打开操作" << endl;
                }
                else if("0" == state)
                {
                    cout << "已经成功执行关闭操作" << endl;
                }
                else
                {
                    cout << "已经推出esp8266终端" << endl;
                    break;
                }
            }
        }
    }

#if 0
                char state;
                int send_length = 0;
                cout << "这是esp32soil终端设别" << endl;
                cout << "请输入操作：" << endl;
                cout << "1表示打开继电器" << endl;
                cout << "0表示关闭继电器" << endl;
                cout << "q表示退出esp32soil终端" << endl;
                switch (state = getchar())
                {
                    case '1':
                        send_length = send(esp32soil, &state, sizeof(char), 0);
                        if(-1 == send_length)
                        {
                            cout << "发送失败" << endl;
                        }        
                        cout << "已经成功执行打开操作" << endl;
                        break;
                    case '0':
                        send_length = send(esp32soil, &state, sizeof(char), 0);
                        if(-1 == send_length)
                        {
                            cout << "发送失败" << endl;
                        }        
                        cout << "已经成功执行关闭操作" << endl;
                        break;
                    case 'q':
                        break;
                    default:
                        cout << "输入有问题，请重新输入" << endl;
                        break;
                }
                if('q' == state)
                {
                    cout << "已经推出esp8266终端" << endl;
                    break;
                }
#endif

}
