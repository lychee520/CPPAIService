#include"../include/AIUtil/AIConfig.h"  // 包含 AIConfig 类的头文件

/**
 * 从文件加载配置
 * @param path 配置文件路径
 * @return 是否加载成功
 */
bool AIConfig::loadFromFile(const std::string& path) {
    std::ifstream file(path);  // 打开配置文件
    if (!file.is_open()) {  // 检查文件是否打开成功
        std::cerr << "[AIConfig] Unable to open configuration file: " << path << std::endl;
        return false;
    }

    json j;  // JSON 对象
    file >> j;  // 从文件中读取 JSON 数据

    // 解析提示词模板
    if (!j.contains("prompt_template") || !j["prompt_template"].is_string()) {
        std::cerr << "[AIConfig] prompt_template is missing" << std::endl;
        return false;
    }
    promptTemplate_ = j["prompt_template"].get<std::string>();  // 获取提示词模板

    // 解析工具列表
    if (j.contains("tools") && j["tools"].is_array()) {
        for (auto& tool : j["tools"]) {  // 遍历工具数组
            AITool t;  // 创建工具对象
            t.name = tool.value("name", "");  // 获取工具名称，默认值为空字符串
            t.desc = tool.value("desc", "");  // 获取工具描述，默认值为空字符串
            if (tool.contains("params") && tool["params"].is_object()) {  // 检查是否有参数
                for (auto& [key, val] : tool["params"].items()) {  // 遍历参数
                    t.params[key] = val.get<std::string>();  // 获取参数值
                }
            }
            tools_.push_back(std::move(t));  // 将工具添加到列表
        }
    }
    return true;  // 加载成功
}

/**
 * 构建工具列表字符串
 * @return 工具列表字符串
 */
std::string AIConfig::buildToolList() const {
    std::ostringstream oss;  // 字符串流
    for (const auto& t : tools_) {  // 遍历工具列表
        oss << t.name << "(";  // 输出工具名称和左括号
        bool first = true;  // 标记是否是第一个参数
        for (const auto& [key, val] : t.params) {  // 遍历参数
            if (!first) oss << ", ";  // 如果不是第一个参数，添加逗号和空格
            oss << key;  // 输出参数名
            first = false;  // 标记为非第一个参数
        }
        oss << ") ¡ú " << t.desc << "\n";  // 输出右括号、箭头和描述
    }
    return oss.str();  // 返回构建好的字符串
}

/**
 * 构建提示词
 * @param userInput 用户输入
 * @return 构建好的提示词
 */
std::string AIConfig::buildPrompt(const std::string& userInput) const {
    std::string result = promptTemplate_;  // 复制提示词模板
    // 替换 {user_input} 为用户输入
    result = std::regex_replace(result, std::regex("\\{user_input\\}"), userInput);
    // 替换 {tool_list} 为工具列表
    result = std::regex_replace(result, std::regex("\\{tool_list\\}"), buildToolList());
    return result;  // 返回构建好的提示词
}

/**
 * 解析 AI 响应
 * @param response AI 响应
 * @return 工具调用信息
 */
AIToolCall AIConfig::parseAIResponse(const std::string& response) const {
    AIToolCall result;  // 工具调用信息
    try {
        // 尝试解析为 JSON
        json j = json::parse(response);

        if (j.contains("tool") && j["tool"].is_string()) {  // 检查是否包含工具调用
            result.toolName = j["tool"].get<std::string>();  // 获取工具名称
            if (j.contains("args") && j["args"].is_object()) {  // 检查是否包含参数
                result.args = j["args"];  // 获取参数
            }
            result.isToolCall = true;  // 标记为工具调用
        }
    }
    catch (...) {
        // 不是 JSON，直接返回非工具调用
        result.isToolCall = false;
    }
    return result;  // 返回工具调用信息
}

/**
 * 构建工具结果提示词
 * @param userInput 用户输入
 * @param toolName 工具名称
 * @param toolArgs 工具参数
 * @param toolResult 工具结果
 * @return 构建好的提示词
 */
std::string AIConfig::buildToolResultPrompt(
    const std::string& userInput,
    const std::string& toolName,
    const json& toolArgs,
    const json& toolResult) const
{
    std::ostringstream oss;  // 字符串流
    // 构建提示词，包含用户输入、工具调用信息和工具结果
    oss << "下面是用户说的话：" << userInput << "\n"
        << "我刚才调用了工具 [" << toolName << "] ，参数为："
        << toolArgs.dump() << "\n"
        << "工具返回的结果如下：\n" << toolResult.dump(4) << "\n"
        << "请根据以上信息，用自然语言回答用户。";
    return oss.str();  // 返回构建好的提示词
}

