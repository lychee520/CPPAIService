#pragma once
#include <string>          // 包含字符串处理头文件
#include <vector>          // 包含向量头文件
#include <utility>         // 包含 pair 头文件
#include <curl/curl.h>     // 包含 curl 头文件
#include <iostream>        // 包含输入输出流头文件
#include <sstream>         // 包含字符串流头文件

#include "../../../../HttpServer/include/utils/JsonUtil.h"  // 包含 JSON 工具类头文件
#include"../../../../HttpServer/include/utils/MysqlUtil.h"  // 包含 MySQL 工具类头文件

#include"AIFactory.h"     // 包含策略工厂头文件
#include"AIConfig.h"      // 包含 AI 配置头文件
#include"AIToolRegistry.h"  // 包含工具注册器头文件


/**
 * AIHelper 类
 * 封装 curl 访问 AI 模型，处理聊天消息和工具调用
 */
class AIHelper {
public:
    /**
     * 构造函数，初始化 API Key 和默认策略
     */
    AIHelper();

    /**
     * 设置策略
     * @param strat 策略指针
     */
    void setStrategy(std::shared_ptr<AIStrategy> strat);

    /**
     * 添加一条消息
     * @param userId 用户 ID
     * @param userName 用户名
     * @param is_user 是否是用户消息
     * @param userInput 消息内容
     * @param sessionId 会话 ID
     */
    void addMessage(int userId, const std::string& userName, bool is_user, const std::string& userInput, std::string sessionId);
    
    /**
     * 恢复一条消息（从数据库加载历史消息时使用）
     * @param userInput 消息内容
     * @param ms 时间戳
     */
    void restoreMessage(const std::string& userInput, long long ms);

    /**
     * 发送聊天消息，返回 AI 的响应内容
     * @param userId 用户 ID
     * @param userName 用户名
     * @param sessionId 会话 ID
     * @param userQuestion 用户问题
     * @param modelType 模型类型
     * @return AI 的响应内容
     */
    std::string chat(int userId, std::string userName, std::string sessionId, std::string userQuestion, std::string modelType);

    /**
     * 发送自定义请求体
     * @param payload 请求体
     * @return 响应
     */
    json request(const json& payload);

    /**
     * 获取消息列表
     * @return 消息列表，每个元素是消息内容和时间戳的 pair
     */
    std::vector<std::pair<std::string, long long>> GetMessages();

private:
    /**
     * 转义字符串，用于 SQL 语句
     * @param input 输入字符串
     * @return 转义后的字符串
     */
    std::string escapeString(const std::string& input);
    
    /**
     * 将消息加入到 MySQL（通过消息队列异步执行）
     * @param userId 用户 ID
     * @param userName 用户名
     * @param is_user 是否是用户消息
     * @param userInput 消息内容
     * @param ms 时间戳
     * @param sessionId 会话 ID
     */
    void pushMessageToMysql(int userId, const std::string& userName, bool is_user, const std::string& userInput, long long ms,std::string sessionId);

    /**
     * 内部方法：执行 curl 请求，返回原始 JSON
     * @param payload 请求体
     * @return 响应 JSON
     */
    json executeCurl(const json& payload);
    
    /**
     * curl 回调函数，把返回的数据写到 string buffer
     * @param contents 数据内容
     * @param size 数据大小
     * @param nmemb 数据块数量
     * @param userp 用户指针（string buffer）
     * @return 写入的字节数
     */
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp);

private:
    std::shared_ptr<AIStrategy> strategy;  // AI 策略指针

    /**
     * 消息列表，存放用户的历史对话
     * 偶数下标代表用户的信息，奇数下标是 AI 返回的内容
     * 每个元素是消息内容和时间戳的 pair
     */
    std::vector<std::pair<std::string, long long>> messages;

};  // 注意：原代码中注释掉的 mysqlUtil_ 已移除
