#pragma once
#include <string>          // 包含字符串处理头文件
#include <unordered_map>   // 包含无序映射头文件
#include <vector>          // 包含向量头文件
#include <regex>           // 包含正则表达式头文件
#include <fstream>         // 包含文件流头文件
#include <sstream>         // 包含字符串流头文件
#include <iostream>        // 包含输入输出流头文件
#include "../../../../HttpServer/include/utils/JsonUtil.h"  // 包含 JSON 工具类头文件


/**
 * AITool 结构体
 * 表示 AI 工具的信息
 */
struct AITool {
    std::string name;  // 工具名称
    std::unordered_map<std::string, std::string> params;  // 工具参数，键为参数名，值为参数描述
    std::string desc;  // 工具描述
};


/**
 * AIToolCall 结构体
 * 表示 AI 工具调用的信息
 */
struct AIToolCall {
    std::string toolName;  // 工具名称
    json args;  // 工具参数
    bool isToolCall = false;  // 是否是工具调用
};


/**
 * AIConfig 类
 * 负责加载和管理 AI 配置，包括提示词模板和工具定义
 */
class AIConfig {
public:
    /**
     * 从文件加载配置
     * @param path 配置文件路径
     * @return 是否加载成功
     */
    bool loadFromFile(const std::string& path);
    
    /**
     * 构建提示词
     * @param userInput 用户输入
     * @return 构建好的提示词
     */
    std::string buildPrompt(const std::string& userInput) const;
    
    /**
     * 解析 AI 响应
     * @param response AI 响应
     * @return 工具调用信息
     */
    AIToolCall parseAIResponse(const std::string& response) const;
    
    /**
     * 构建工具结果提示词
     * @param userInput 用户输入
     * @param toolName 工具名称
     * @param toolArgs 工具参数
     * @param toolResult 工具结果
     * @return 构建好的提示词
     */
    std::string buildToolResultPrompt(const std::string& userInput,const std::string& toolName,const json& toolArgs,const json& toolResult) const;

private:
    std::string promptTemplate_;  // 提示词模板
    std::vector<AITool> tools_;  // 工具列表

    /**
     * 构建工具列表字符串
     * @return 工具列表字符串
     */
    std::string buildToolList() const;
};
