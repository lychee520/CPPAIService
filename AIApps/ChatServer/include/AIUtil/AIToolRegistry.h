#pragma once
#include <string>          // 包含字符串处理头文件
#include <unordered_map>   // 包含无序映射头文件
#include <functional>      // 包含函数对象头文件
#include <stdexcept>       // 包含异常头文件
#include <iostream>        // 包含输入输出流头文件
#include <ctime>           // 包含时间头文件
#include <curl/curl.h>     // 包含 curl 头文件
#include "../../../../HttpServer/include/utils/JsonUtil.h"  // 包含 JSON 工具类头文件

/**
 * AIToolRegistry 类
 * 工具注册器，用于注册和调用 AI 工具
 */
class AIToolRegistry {
public:
    // 定义工具函数类型
    using ToolFunc = std::function<json(const json&)>;

    /**
     * 构造函数
     * 注册默认工具
     */
    AIToolRegistry();

    /**
     * 注册工具
     * @param name 工具名称
     * @param func 工具函数
     */
    void registerTool(const std::string& name, ToolFunc func);
    
    /**
     * 调用工具
     * @param name 工具名称
     * @param args 工具参数
     * @return 工具执行结果
     */
    json invoke(const std::string& name, const json& args) const;
    
    /**
     * 检查工具是否存在
     * @param name 工具名称
     * @return 是否存在
     */
    bool hasTool(const std::string& name) const;

private:
    std::unordered_map<std::string, ToolFunc> tools_;  // 工具映射

    /**
     * curl 回调函数，把返回的数据写到 string
     * @param contents 数据内容
     * @param size 数据大小
     * @param nmemb 数据块数量
     * @param output 输出字符串
     * @return 写入的字节数
     */
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* output);
    
    /**
     * 获取天气信息
     * @param args 工具参数
     * @return 天气信息
     */
    static json getWeather(const json& args);
    
    /**
     * 获取当前时间
     * @param args 工具参数
     * @return 当前时间
     */
    static json getTime(const json& args);
};
