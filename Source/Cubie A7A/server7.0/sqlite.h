#ifndef __SQLITE_H__
#define __SQLITE_H__

#include <sqlite3.h>
#include <iostream>
#include <string>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <unistd.h>

using namespace std;

//声明数据库指针
extern sqlite3 *db;
//接收到所有的数据构成的数据结构
typedef struct sqlite_data
{
    string time_date;   //时间
    int temperature;    //温度
    int humidity;       //湿度
    string soil;        //土壤湿度
}sql_data;
//数据结构体，这里注意不能放在上面一起写
extern sql_data data;
//sqlite数据库条件变量
extern pthread_cond_t sql_cond;
//sqlite数据库互斥锁
extern pthread_mutex_t sql_mut;

//作用：创建数据库和数据库里面的表单
//参数：db：数据库指针，name：数据库名字
//返回值：成功返回0，失败返回-1
int sqlite_create_table(sqlite3 **db, const char *name);

//作用：向数据库表单中插入时间、温度、湿度等数据
//参数：db：数据库指针，time_date：本地时间，temperature：温度，humidity：湿度, soil: 土壤湿度
//返回值：成功返回0, 失败返回-1
int sqlite_add_data(sqlite3 *db, string time_date, short int temperature, short int humidity, string siol);

//作用：关闭数据库
//参数：db：数据库指针
//返回值：成功返回0
int sqlite_close(sqlite3 *db);

//作用：sqlite数据库添加数据线程函数
//参数：arg：线程传递数据
//返回值：无
void *thread_sqlite(void *arg);

#endif
