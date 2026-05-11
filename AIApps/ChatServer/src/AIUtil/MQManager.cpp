#include"../include/AIUtil/MQManager.h"  // 包含 MQManager 类的头文件

// ------------------- MQManager -------------------

/**
 * MQManager 构造函数
 * 初始化连接池，创建指定数量的 RabbitMQ 连接
 * @param poolSize 连接池大小
 */
MQManager::MQManager(size_t poolSize)
    : poolSize_(poolSize), counter_(0) {
    for (size_t i = 0; i < poolSize_; ++i) {
        auto conn = std::make_shared<MQConn>();
        // 创建 RabbitMQ 通道，连接到本地服务器
        conn->channel = AmqpClient::Channel::Create("localhost", 5672, "guest", "guest", "/");

        pool_.push_back(conn);  // 将连接添加到连接池
    }
}

/**
 * 发布消息到指定队列
 * 使用轮询方式选择连接，提高并发性能
 * @param queue 队列名称
 * @param msg 消息内容
 */
void MQManager::publish(const std::string& queue, const std::string& msg) {
    // 使用原子计数器轮询选择连接
    size_t index = counter_.fetch_add(1) % poolSize_;
    auto& conn = pool_[index];

    // 加锁保护通道操作
    std::lock_guard<std::mutex> lock(conn->mtx);
    // 创建消息对象
    auto message = AmqpClient::BasicMessage::Create(msg);
    // 发布消息到指定队列
    conn->channel->BasicPublish("", queue, message);
}

// ------------------- RabbitMQThreadPool -------------------

/**
 * 启动线程池
 * 创建指定数量的工作线程，每个线程独立消费队列消息
 */
void RabbitMQThreadPool::start() {
    for (int i = 0; i < thread_num_; ++i) {
        // 创建工作线程
        workers_.emplace_back(&RabbitMQThreadPool::worker, this, i);
    }
}

/**
 * 关闭线程池
 * 停止所有工作线程，等待线程结束
 */
void RabbitMQThreadPool::shutdown() {
    stop_ = true;  // 设置停止标志
    // 等待所有线程结束
    for (auto& t : workers_) {
        if (t.joinable()) t.join();
    }
}

/**
 * 工作线程函数
 * 每个线程独立连接到 RabbitMQ，消费队列中的消息
 * @param id 线程 ID
 */
void RabbitMQThreadPool::worker(int id) {
    try {
        // 每个线程都有自己独立的通道
        auto channel = AmqpClient::Channel::Create(rabbitmq_host_, 5672, "guest", "guest", "/");
        // 声明队列，设置 exclusive 为 true，确保队列独占
        channel->DeclareQueue(queue_name_, false, true, false, false);
        // 防止通道错误：403: AMQP_BASIC_CONSUME_METHOD caused: ACCESS_REFUSED - queue 
        // 'sql_queue' in vhost '/' in exclusive use
        // std::string consumer_tag = channel->BasicConsume(queue_name_, "");
        // 开始消费队列，设置 ack 为 true（自动确认）
        std::string consumer_tag = channel->BasicConsume(queue_name_, "", true, false, false);

        // 设置 QoS 为 1，确保公平分发
        channel->BasicQos(consumer_tag, 1); 

        // 消费消息循环
        while (!stop_) {
            AmqpClient::Envelope::ptr_t env;
            // 等待消息，超时时间为 500ms
            bool ok = channel->BasicConsumeMessage(consumer_tag, env, 500); 
            if (ok && env) {
                // 获取消息内容
                std::string msg = env->Message()->Body();
                // 调用处理函数处理消息
                handler_(msg);          
                // 手动确认消息
                channel->BasicAck(env); 
            }
        }

        // 取消消费
        channel->BasicCancel(consumer_tag);
    }
    catch (const std::exception& e) {
        // 捕获异常并输出错误信息
        std::cerr << "Thread " << id << " exception: " << e.what() << std::endl;
    }
}
