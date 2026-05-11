#include"../include/AIUtil/AIStrategy.h"  // 包含 AIStrategy 类的头文件
#include"../include/AIUtil/AIFactory.h"  // 包含 StrategyFactory 类的头文件

/**
 * 获取阿里云 API URL
 * @return API URL
 */
std::string AliyunStrategy::getApiUrl() const {
    return "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";
}

/**
 * 获取阿里云 API Key
 * @return API Key
 */
std::string AliyunStrategy::getApiKey()const {
    return apiKey_;
}

/**
 * 获取阿里云模型名称
 * @return 模型名称
 */
std::string AliyunStrategy::getModel() const {
    return "qwen-plus";
}

/**
 * 构建阿里云请求
 * @param messages 消息列表
 * @return 请求 JSON
 */
json AliyunStrategy::buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const {
    json payload;
    payload["model"] = getModel();
    json msgArray = json::array();

    for (size_t i = 0; i < messages.size(); ++i) {
        json msg;
        if (i % 2 == 0) {
            msg["role"] = "user";
        }
        else {
            msg["role"] = "assistant";
        }
        msg["content"] = messages[i].first;
        msgArray.push_back(msg);
    }
    payload["messages"] = msgArray;
    return payload;
}

/**
 * 解析阿里云响应
 * @param response 响应 JSON
 * @return 解析后的响应内容
 */
std::string AliyunStrategy::parseResponse(const json& response) const {
    if (response.contains("choices") && !response["choices"].empty()) {
        return response["choices"][0]["message"]["content"];
    }
    return {};
}

/**
 * 获取豆包 API URL
 * @return API URL
 */
std::string DouBaoStrategy::getApiUrl()const {
    return "https://ark.cn-beijing.volces.com/api/v3/chat/completions";
}

/**
 * 获取豆包 API Key
 * @return API Key
 */
std::string DouBaoStrategy::getApiKey()const {
    return apiKey_;
}

/**
 * 获取豆包模型名称
 * @return 模型名称
 */
std::string DouBaoStrategy::getModel() const {
    return "doubao-seed-1-6-thinking-250715";
}

/**
 * 构建豆包请求
 * @param messages 消息列表
 * @return 请求 JSON
 */
json DouBaoStrategy::buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const {
    json payload;
    payload["model"] = getModel();
    json msgArray = json::array();

    for (size_t i = 0; i < messages.size(); ++i) {
        json msg;
        if (i % 2 == 0) {
            msg["role"] = "user";
        }
        else {
            msg["role"] = "assistant";
        }
        msg["content"] = messages[i].first;
        msgArray.push_back(msg);
    }
    payload["messages"] = msgArray;
    return payload;
}

/**
 * 解析豆包响应
 * @param response 响应 JSON
 * @return 解析后的响应内容
 */
std::string DouBaoStrategy::parseResponse(const json& response) const {
    if (response.contains("choices") && !response["choices"].empty()) {
        return response["choices"][0]["message"]["content"];
    }
    return {};
}

/**
 * 获取阿里云 RAG API URL
 * @return API URL
 */
std::string AliyunRAGStrategy::getApiUrl() const {
    const char* key = std::getenv("Knowledge_Base_ID");
    if (!key) throw std::runtime_error("Knowledge_Base_ID not found!");
    std::string id(key);
    // 拼接知识库 ID
    return "https://dashscope.aliyuncs.com/api/v1/apps/"+id+"/completion";
}

/**
 * 获取阿里云 RAG API Key
 * @return API Key
 */
std::string AliyunRAGStrategy::getApiKey()const {
    return apiKey_;
}

/**
 * 获取阿里云 RAG 模型名称
 * @return 模型名称（RAG 不需要指定模型）
 */
std::string AliyunRAGStrategy::getModel() const {
    return ""; // 不需要模型
}

/**
 * 构建阿里云 RAG 请求
 * @param messages 消息列表
 * @return 请求 JSON
 */
json AliyunRAGStrategy::buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const {
    json payload;
    json msgArray = json::array();
    for (size_t i = 0; i < messages.size(); ++i) {
        json msg;
        msg["role"] = (i % 2 == 0 ? "user" : "assistant");
        msg["content"] = messages[i].first;
        msgArray.push_back(msg);
    }
    payload["input"]["messages"] = msgArray;
    payload["parameters"] = json::object(); 
    return payload;
}

/**
 * 解析阿里云 RAG 响应
 * @param response 响应 JSON
 * @return 解析后的响应内容
 */
std::string AliyunRAGStrategy::parseResponse(const json& response) const {
    if (response.contains("output") && response["output"].contains("text")) {
        return response["output"]["text"];
    }
    return {};
}

/**
 * 获取阿里云 MCP API URL
 * @return API URL
 */
std::string AliyunMcpStrategy::getApiUrl() const {
    return "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";
}

/**
 * 获取阿里云 MCP API Key
 * @return API Key
 */
std::string AliyunMcpStrategy::getApiKey()const {
    return apiKey_;
}

/**
 * 获取阿里云 MCP 模型名称
 * @return 模型名称
 */
std::string AliyunMcpStrategy::getModel() const {
    return "qwen-plus";
}

/**
 * 构建阿里云 MCP 请求
 * @param messages 消息列表
 * @return 请求 JSON
 */
json AliyunMcpStrategy::buildRequest(const std::vector<std::pair<std::string, long long>>& messages) const {
    json payload;
    payload["model"] = getModel();
    json msgArray = json::array();

    for (size_t i = 0; i < messages.size(); ++i) {
        json msg;
        if (i % 2 == 0) {
            msg["role"] = "user";
        }
        else {
            msg["role"] = "assistant";
        }
        msg["content"] = messages[i].first;
        msgArray.push_back(msg);
    }
    payload["messages"] = msgArray;
    return payload;
}

/**
 * 解析阿里云 MCP 响应
 * @param response 响应 JSON
 * @return 解析后的响应内容
 */
std::string AliyunMcpStrategy::parseResponse(const json& response) const {
    if (response.contains("choices") && !response["choices"].empty()) {
        return response["choices"][0]["message"]["content"];
    }
    return {};
}

// 注册策略
static StrategyRegister<AliyunStrategy> regAliyun("1");      // 注册阿里云策略
static StrategyRegister<DouBaoStrategy> regDoubao("2");       // 注册豆包策略
static StrategyRegister<AliyunRAGStrategy> regAliyunRag("3");  // 注册阿里云 RAG 策略
static StrategyRegister<AliyunMcpStrategy> regAliyunMcp("4");  // 注册阿里云 MCP 策略