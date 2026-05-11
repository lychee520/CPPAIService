#include"../include/AIUtil/AIHelper.h"  // 包含 AIHelper 类的头文件
#include"../include/AIUtil/MQManager.h"  // 包含消息队列管理器头文件
#include <stdexcept>       // 包含异常头文件
#include<chrono>           // 包含时间头文件

/**
 * 构造函数
 * 初始化默认策略为阿里云大模型
 */
AIHelper::AIHelper() {
    //默认使用阿里云大模型
    strategy = StrategyFactory::instance().create("1");
}

/**
 * 设置策略
 * @param strat 策略指针
 */
void AIHelper::setStrategy(std::shared_ptr<AIStrategy> strat) {
    strategy = strat;
}


// 设置默认模型（已注释）
//void AIHelper::setModel(const std::string& modelName) {
//  model_ = modelName;
//}

/**
 * 添加一条用户消息
 * @param userId 用户 ID
 * @param userName 用户名
 * @param is_user 是否是用户消息
 * @param userInput 消息内容
 * @param sessionId 会话 ID
 */
void AIHelper::addMessage(int userId,const std::string& userName, bool is_user,const std::string& userInput, std::string sessionId) {
    // 获取当前时间戳
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    
    // 添加消息到列表
    messages.push_back({ userInput,ms });
    
    // 消息队列异步入库
    pushMessageToMysql(userId, userName, is_user, userInput, ms, sessionId);
}

/**
 * 恢复一条消息（从数据库加载历史消息时使用）
 * @param userInput 消息内容
 * @param ms 时间戳
 */
void AIHelper::restoreMessage(const std::string& userInput,long long ms) {
    messages.push_back({ userInput,ms });
}


/**
 * 发送聊天消息，返回 AI 的响应内容
 * @param userId 用户 ID
 * @param userName 用户名
 * @param sessionId 会话 ID
 * @param userQuestion 用户问题
 * @param modelType 模型类型
 * @return AI 的响应内容
 */
std::string AIHelper::chat(int userId,std::string userName, std::string sessionId, std::string userQuestion, std::string modelType) {
    // 设置策略
    setStrategy(StrategyFactory::instance().create(modelType));

    // 检查是否支持 MCP（模型调用协议）
    if (false == strategy->isMCPModel) {
        // 不支持 MCP，直接发送消息
        addMessage(userId, userName, true, userQuestion, sessionId);
        json payload = strategy->buildRequest(this->messages);

        // 执行请求
        json response = executeCurl(payload);
        std::string answer = strategy->parseResponse(response);
        addMessage(userId, userName, false, answer, sessionId);
        return answer.empty() ? "[Error] 无法解析响应" : answer;
    }
    
    // 支持 MCP，处理工具调用
    AIConfig config;
    config.loadFromFile("../AIApps/ChatServer/resource/config.json");
    std::string tempUserQuestion =config.buildPrompt(userQuestion);
    std::cout << "tempUserQuestion is " << tempUserQuestion << std::endl;
    messages.push_back({ tempUserQuestion, 0 });

    json firstReq = strategy->buildRequest(this->messages);
    json firstResp = executeCurl(firstReq);
    std::string aiResult = strategy->parseResponse(firstResp);
    // 用完立即移除提示词
    messages.pop_back();

    std::cout << "aiResult is " << aiResult << std::endl;
    // 解析 AI 响应（是否工具调用）
    AIToolCall call = config.parseAIResponse(aiResult);

    // 情况 1：AI 不调用工具
    if (!call.isToolCall) {
        addMessage(userId, userName, true, userQuestion, sessionId);
        addMessage(userId, userName, false, aiResult, sessionId);

        std::cout << "No tools required" << std::endl;
        return aiResult;
    }

    // 情况 2：AI 要调用工具
    json toolResult;
    AIToolRegistry registry;

    try {
        // 调用工具
        toolResult = registry.invoke(call.toolName, call.args);
        std::cout << "Tool call success" << std::endl;
    }
    catch (const std::exception& e) {
        // 工具调用失败
        std::string err = "[工具调用失败] " + std::string(e.what());
        addMessage(userId, userName, true, userQuestion, sessionId);
        addMessage(userId, userName, false, err, sessionId);

        std::cout << "Tool call failed" << std::endl << std::string(e.what());
        return err;
    }

    // 第二次调用 AI，提供工具执行结果
    std::string secondPrompt = config.buildToolResultPrompt(userQuestion, call.toolName, call.args, toolResult);
    
    std::cout << "secondPrompt is " << secondPrompt << std::endl;
    messages.push_back({ secondPrompt, 0 });

    json secondReq = strategy->buildRequest(messages);
    json secondResp = executeCurl(secondReq);
    std::string finalAnswer = strategy->parseResponse(secondResp);
    // 删除包含提示词的信息
    messages.pop_back();

    std::cout << "finalAnswer is " << finalAnswer << std::endl;

    addMessage(userId, userName, true, userQuestion, sessionId);
    addMessage(userId, userName, false, finalAnswer, sessionId);
    return finalAnswer;

}

/**
 * 发送自定义请求体
 * @param payload 请求体
 * @return 响应
 */
json AIHelper::request(const json& payload) {
    return executeCurl(payload);
}

/**
 * 获取消息列表
 * @return 消息列表，每个元素是消息内容和时间戳的 pair
 */
std::vector<std::pair<std::string, long long>> AIHelper::GetMessages() {
    return this->messages;
}


/**
 * 内部方法：执行 curl 请求
 * @param payload 请求体
 * @return 响应 JSON
 */
json AIHelper::executeCurl(const json& payload) {
    CURL* curl = curl_easy_init();  // 初始化 curl
    if (!curl) {
        throw std::runtime_error("Failed to initialize curl");
    }

    std::cout<<"test "<< strategy->getApiUrl().c_str()<<' '<< strategy->getApiKey()<<std::endl;

    std::string readBuffer;  // 存储响应数据
    struct curl_slist* headers = nullptr;  // HTTP 头
    std::string authHeader = "Authorization: Bearer " + strategy->getApiKey();  // 认证头

    // 添加 HTTP 头
    headers = curl_slist_append(headers, authHeader.c_str());
    headers = curl_slist_append(headers, "Content-Type: application/json");

    std::string payloadStr = payload.dump();  // 将请求体转换为字符串

    // 设置 curl 选项
    curl_easy_setopt(curl, CURLOPT_URL, strategy->getApiUrl().c_str());  // 设置 URL
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);  // 设置 HTTP 头
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payloadStr.c_str());  // 设置请求体
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);  // 设置回调函数
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);  // 设置回调数据

    // 执行请求
    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);  // 释放 HTTP 头
    curl_easy_cleanup(curl);  // 清理 curl

    // 检查请求是否成功
    if (res != CURLE_OK) {
        throw std::runtime_error("curl_easy_perform() failed: " + std::string(curl_easy_strerror(res)));
    }

    // 解析响应 JSON
    try {
        return json::parse(readBuffer);
    }
    catch (...) {
        throw std::runtime_error("Failed to parse JSON response: " + readBuffer);
    }
}

/**
 * curl 回调函数，把返回的数据写到 string buffer
 * @param contents 数据内容
 * @param size 数据大小
 * @param nmemb 数据块数量
 * @param userp 用户指针（string buffer）
 * @return 写入的字节数
 */
size_t AIHelper::WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t totalSize = size * nmemb;  // 计算总大小
    std::string* buffer = static_cast<std::string*>(userp);  // 转换用户指针
    buffer->append(static_cast<char*>(contents), totalSize);  // 追加数据
    return totalSize;  // 返回写入的字节数
}

/**
 * 转义字符串，用于 SQL 语句
 * @param input 输入字符串
 * @return 转义后的字符串
 */
std::string AIHelper::escapeString(const std::string& input) {
    std::string output;
    output.reserve(input.size() * 2);  // 预分配空间
    for (char c : input) {
        switch (c) {
            case '\\': output += "\\\\"; break;  // 转义反斜杠
            case '\'': output += "\\'"; break;    // 转义单引号
            case '\"': output += "\\\""; break;  // 转义双引号
            case '\n': output += "\\n"; break;    // 转义换行
            case '\r': output += "\\r"; break;    // 转义回车
            case '\t': output += "\\t"; break;    // 转义制表符
            default:   output += c; break;         // 其他字符不变
        }
    }
    return output;
}


/**
 * 将消息加入到 MySQL（通过消息队列异步执行）
 * @param userId 用户 ID
 * @param userName 用户名
 * @param is_user 是否是用户消息
 * @param userInput 消息内容
 * @param ms 时间戳
 * @param sessionId 会话 ID
 */
void AIHelper::pushMessageToMysql(int userId, const std::string& userName, bool is_user, const std::string& userInput,long long ms, std::string sessionId) {
    // 转义字符串，防止 SQL 注入
    std::string safeUserName = escapeString(userName);
    std::string safeUserInput = escapeString(userInput);

    // 构建 SQL 语句
    std::string sql = "INSERT INTO chat_message (id, username, session_id, is_user, content, ts) VALUES ("
        + std::to_string(userId) + ", "
        + "'" + safeUserName + "', "
        + sessionId + ", "
        + std::to_string(is_user ? 1 : 0) + ", "
        + "'" + safeUserInput + "', "
        + std::to_string(ms) + ")";

    // 改成消息队列异步执行 mysql 操作，用于流量削峰与解耦逻辑
    // mysqlUtil_.executeUpdate(sql);

    MQManager::instance().publish("sql_queue", sql);  // 发布到消息队列
}