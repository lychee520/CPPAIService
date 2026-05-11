#include <string>         // 包含字符串处理头文件
#include <iostream>        // 包含输入输出流头文件
#include <thread>          // 包含线程相关头文件
#include <chrono>          // 包含时间相关头文件
#include <muduo/net/TcpServer.h>  // 包含 Muduo 网络库的 TcpServer 类
#include <muduo/base/Logging.h>   // 包含 Muduo 日志库
#include <muduo/net/EventLoop.h>  // 包含 Muduo 事件循环类

#include"../include/ChatServer.h"  // 包含 ChatServer 类的头文件

// RabbitMQ 相关配置
const std::string RABBITMQ_HOST = "localhost";  // RabbitMQ 服务器地址
const std::string QUEUE_NAME = "sql_queue";     // 消息队列名称
const int THREAD_NUM = 2;                        // 线程池大小

/**
 * 执行 MySQL 操作的回调函数
 * @param sql 要执行的 SQL 语句
 */
void executeMysql(const std::string sql) {
    http::MysqlUtil mysqlUtil_;  // 创建 MySQL 工具类实例
    mysqlUtil_.executeUpdate(sql);  // 执行更新操作
}

/**
 * 程序主函数
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 程序退出状态
 */
int main(int argc, char* argv[]) {
	LOG_INFO << "pid = " << getpid();  // 记录进程 ID
	std::string serverName = "ChatServer";  // 服务器名称
	int port = 80;  // 默认端口号
    
    // 解析命令行参数
    int opt;  // 存储命令行选项
    const char* str = "p:";  // 命令行选项格式，p 表示端口号
    while ((opt = getopt(argc, argv, str)) != -1)  // 循环解析命令行参数
    {
        switch (opt)  // 根据选项类型处理
        {
        case 'p':  // 如果是 -p 选项，表示指定端口号
        {
            port = atoi(optarg);  // 将参数转换为整数作为端口号
            break;
        }
        default:  // 其他选项，不做处理
            break;
        }
    }
    
    muduo::Logger::setLogLevel(muduo::Logger::WARN);  // 设置日志级别为警告
    ChatServer server(port, serverName);  // 创建 ChatServer 实例
    server.setThreadNum(4);  // 设置服务器线程数为 4
    
    std::this_thread::sleep_for(std::chrono::seconds(2));  // 休眠 2 秒，等待服务器初始化
    
    server.initChatMessage();  // 初始化聊天消息，从数据库加载历史记录

    // 创建 RabbitMQ 线程池，用于异步执行 MySQL 操作
    RabbitMQThreadPool pool(RABBITMQ_HOST, QUEUE_NAME, THREAD_NUM, executeMysql);
    pool.start();  // 启动线程池

    server.start();  // 启动服务器
}
