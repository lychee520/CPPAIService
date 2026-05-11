#pragma once

#include <SimpleAmqpClient/SimpleAmqpClient.h>  // 包含 RabbitMQ 客户端库
#include <vector>          // 包含向量头文件
#include <mutex>           // 包含互斥锁头文件
#include <memory>          // 包含智能指针头文件
#include <atomic>          // 包含原子操作头文件
#include <thread>          // 包含线程头文件
#include <iostream>         // 包含输入输出流头文件
#include <chrono>          // 包含时间头文件
#include <functional>       // 包含函数对象头文件

/**
 * MQManager 类
 * RabbitMQ 连接池管理器，用于发布消息到 RabbitMQ 队列
 * 采用单例模式和连接池模式，提高性能和资源利用率
 */
class MQManager {
public:
    /**
     * 获取 MQManager 单例
     * @return MQManager 实例
     */
    static MQManager& instance() {
        static MQManager mgr;  // 静态局部变量，实现单例模式
        return mgr;
    }

    /**
     * 发布消息到指定队列
     * @param queue 队列名称
     * @param msg 消息内容
     */
    void publish(const std::string& queue, const std::string& msg);

private:
    /**
     * MQConn 结构体
     * 封装 RabbitMQ 连接和互斥锁
     */
    struct MQConn {
        AmqpClient::Channel::ptr_t channel;  // RabbitMQ 通道
        std::mutex mtx;                       // 互斥锁，保护通道操作
    };

    /**
     * 构造函数
     * @param poolSize 连接池大小
     */
    MQManager(size_t poolSize = 5);

    // 禁止拷贝和赋值，确保单例
    MQManager(const MQManager&) = delete;
    MQManager& operator=(const MQManager&) = delete;

    std::vector<std::shared_ptr<MQConn>> pool_;  // 连接池
    size_t poolSize_;                            // 连接池大小
    std::atomic<size_t> counter_;                 // 原子计数器，用于轮询选择连接
};

/**
 * RabbitMQThreadPool 类
 * RabbitMQ 线程池，用于消费队列中的消息
 * 支持多线程并发处理消息，提高消息处理效率
 */
class RabbitMQThreadPool {
public:
    // 定义消息处理函数类型
    using HandlerFunc = std::function<void(const std::string&)>;

    /**
     * 构造函数
     * @param host RabbitMQ 服务器地址
     * @param queue 队列名称
     * @param thread_num 线程数量
     * @param handler 消息处理函数
     */
    RabbitMQThreadPool(const std::string& host,
        const std::string& queue,
        int thread_num,
        HandlerFunc handler)
        : stop_(false),
        rabbitmq_host_(host),
        queue_name_(queue),
        thread_num_(thread_num),
        handler_(handler) {}

    /**
     * 启动线程池
     */
    void start();
    
    /**
     * 关闭线程池
     */
    void shutdown();

    /**
     * 析构函数
     */
    ~RabbitMQThreadPool() {
        shutdown();
    }

private:
    /**
     * 工作线程函数
     * @param id 线程 ID
     */
    void worker(int id);

private:
    std::vector<std::thread> workers_;  // 工作线程列表
    std::atomic<bool> stop_;            // 停止标志
    std::string queue_name_;             // 队列名称
    int thread_num_;                    // 线程数量
    std::string rabbitmq_host_;         // RabbitMQ 服务器地址
    HandlerFunc handler_;               // 消息处理函数
};
