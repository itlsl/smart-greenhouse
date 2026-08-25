#include "sqlite.h"

//作用：创建数据库和数据库里面的表单
//参数：db：数据库指针，name：数据库名字
//返回值：成功返回0，失败返回-1
int sqlite_create_table(sqlite3 **db, const char *name)
{
    //打开数据库
    int rc = sqlite3_open(name, db);
    if(1 == rc)
    {
        cout << string(name) + "数据库打开失败" << endl;
        sqlite3_close(*db);
        return -1;
    }
    else
    {
        cout << string(name) + "数据库已经成功打开" << endl;
    }

    //插入数据库表单
    //这里的sqlite语句一定要加if not exists， 不然重启服务会不能往数据库插入数据
    string sql = "create table if not exists data ( date_time text not null, temperature tinyint not null, humidity tinyint not null, soil text not null );";
    char *zErrMsg = 0;
    rc = sqlite3_exec(*db, sql.data(), 0, 0, &zErrMsg);
    if(SQLITE_OK != rc)
    {
        cout << "sql执行语句错误：" << zErrMsg << endl;
        sqlite3_close(*db);
        return -1;
    }
    cout << "创建表成功 " << endl;

    return 0;
}

//作用：向数据库表单中插入时间、温度、湿度等数据
//参数：db：数据库指针，time_date：本地时间，temperature：温度，humidity：湿度
//返回值：成功返回0, 失败返回-1
int sqlite_add_data(sqlite3 *db, string time_date, short int temperature, short int humidity, string soil)
{
    //向数据库中插入数据
    string sql = "insert into data (date_time, temperature, humidity, soil) values('" + time_date + "', " + to_string(temperature) + ", " + to_string(humidity) + ", '" + soil + "');";
    //cout << sql << endl;

    char *zErrMsg = 0;
    int rc = sqlite3_exec(db, sql.data(), 0, 0, &zErrMsg);
    if(SQLITE_OK != rc)
    {
        cout << "数据库插入数据失败" << endl;
        sqlite3_close(db);
        return -1;
    }
    //cout << "插入数据成功" << endl;

    return 0;
}

//作用：关闭数据库
//参数：db：数据库指针
//返回值：成功返回0
int sqlite_close(sqlite3 *db)
{
    sqlite3_close(db);
    cout << "成功关闭数据库" << endl;
    return 0;
}

//作用：sqlite数据库添加数据线程函数
//参数：arg：线程传递数据
//返回值：无
void *thread_sqlite(void *arg)
{
    //当数据接收齐全后向数据库表单中插入数据
    while(1)
    {
        //加锁
        pthread_mutex_lock(&sql_mut);
        //等待sqlite条件变量
        pthread_cond_wait(&sql_cond, &sql_mut);

        //打印调试输出
#if 0
        cout << "时间: " << data.time_date << endl;
        cout << "温度: " << data.temperature << endl;
        cout << "湿度：" << data.humidity << endl;
        cout << "土壤湿度：" << data.soil << endl;
#endif
        //向数据库中插入数据
        sqlite_add_data(db, data.time_date, data.temperature, data.humidity, data.soil);
        //解锁
        pthread_mutex_unlock(&sql_mut);
    }
    //关闭数据库
    sqlite_close(db);
}

