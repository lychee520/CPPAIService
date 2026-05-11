#pragma once
#include <string>          // 包含字符串处理头文件
#include <vector>          // 包含向量头文件
#include <utility>         // 包含 pair 头文件
#include <iostream>        // 包含输入输出流头文件
#include <sstream>         // 包含字符串流头文件
#include <memory>          // 包含智能指针头文件

#include "../../../../HttpServer/include/utils/JsonUtil.h"  // 包含 JSON 工具类头文件



/**
 * AIStrategy 类
 * AI 策略接口，定义了与 AI 模型交互的方法
 */
class AIStrategy {
public:
    virtual ~AIStrategy() = default;  // 虚析构函数

    /**
     * 获取 API URL
     * @return API URL
     */
    virtual std::string getApiUrl() const = 0;

    /**
     * 获取 API Key
     * @return API Key
     */
    virtual std::string getApiKey() const = 0;

    /**
     * 获取模型名称
     * @return 模型名称
     */
    virtual std::string getModel() const = 0;

    /**
     * 构建请求
     * @param messages 消息列表
     * @return 请求 JSON
     */
    virtual json buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const = 0;

    /**
     * 解析响应
     * @param response 响应 JSON
     * @return 解析后的响应内容
     */
    virtual std::string parseResponse(const json& response) const = 0;

    bool isMCPModel = false;  // 是否支持 MCP（模型调用协议）

};

/**
 * AliyunStrategy 类
 * 阿里云大模型策略
 */
class AliyunStrategy : public AIStrategy {

public:
    /**
     * 构造函数
     * 从环境变量获取 API Key
     */
    AliyunStrategy() {
        const char* key = std::getenv("DASHSCOPE_API_KEY");
        if (!key) throw std::runtime_error("Aliyun API Key not found!");
        apiKey_ = key;
        isMCPModel = false;
    }

    std::string getApiUrl() const override;
    std::string getApiKey() const override;
    std::string getModel() const override;

    json buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const override;
    std::string parseResponse(const json& response) const override;

private:
    std::string apiKey_;  // API Key
};

/**
 * DouBaoStrategy 类
 * 豆包大模型策略
 */
class DouBaoStrategy : public AIStrategy {

public:
    /**
     * 构造函数
     * 从环境变量获取 API Key
     */
    DouBaoStrategy() {
        const char* key = std::getenv("DOUBAO_API_KEY");
        if (!key) throw std::runtime_error("DOUBAO API Key not found!");
        apiKey_ = key;
        isMCPModel = false;
    }
    
    std::string getApiUrl() const override;
    std::string getApiKey() const override;
    std::string getModel() const override;

    json buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const override;
    std::string parseResponse(const json& response) const override;

private:
    std::string apiKey_;  // API Key
};

/**
 * AliyunRAGStrategy 类
 * 阿里云 RAG 大模型策略
 */
class AliyunRAGStrategy : public AIStrategy {

public:
    /**
     * 构造函数
     * 从环境变量获取 API Key
     */
    AliyunRAGStrategy() {
        const char* key = std::getenv("DASHSCOPE_API_KEY");
        if (!key) throw std::runtime_error("Aliyun API Key not found!");
        apiKey_ = key;
        isMCPModel = false;
    }

    std::string getApiUrl() const override;
    std::string getApiKey() const override;
    std::string getModel() const override;

    json buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const override;
    std::string parseResponse(const json& response) const override;

private:
    std::string apiKey_;  // API Key
};

/**
 * AliyunMcpStrategy 类
 * 阿里云 MCP 大模型策略（支持工具调用）
 */
class AliyunMcpStrategy : public AIStrategy {

public:
    /**
     * 构造函数
     * 从环境变量获取 API Key
     */
    AliyunMcpStrategy() {
        const char* key = std::getenv("DASHSCOPE_API_KEY");
        if (!key) throw std::runtime_error("Aliyun API Key not found!");
        apiKey_ = key;
        isMCPModel = true;  // 支持 MCP
    }

    std::string getApiUrl() const override;
    std::string getApiKey() const override;
    std::string getModel() const override;

    json buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const override;
    std::string parseResponse(const json& response) const override;

private:
    std::string apiKey_;  // API Key
};







