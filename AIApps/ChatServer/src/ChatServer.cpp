#include "../include/handlers/ChatLoginHandler.h"      // 登录处理器头文件
#include "../include/handlers/ChatRegisterHandler.h"   // 注册处理器头文件
#include "../include/handlers/ChatLogoutHandler.h"     // 登出处理器头文件
#include"../include/handlers/ChatHandler.h"           // 聊天页面处理器头文件
#include"../include/handlers/ChatEntryHandler.h"      // 入口页面处理器头文件
#include"../include/handlers/ChatSendHandler.h"       // 发送消息处理器头文件
#include"../include/handlers/AIMenuHandler.h"         // AI 菜单处理器头文件
#include"../include/handlers/AIUploadSendHandler.h"   // AI 上传发送处理器头文件
#include"../include/handlers/AIUploadHandler.h"       // AI 上传处理器头文件
#include"../include/handlers/ChatHistoryHandler.h"    // 历史消息处理器头文件


#include"../include/handlers/ChatCreateAndSendHandler.h"  // 创建会话并发送消息处理器头文件
#include"../include/handlers/ChatSessionsHandler.h"       // 会话列表处理器头文件
#include"../include/handlers/ChatSpeechHandler.h"         // 语音处理器头文件

#include "../include/ChatServer.h"                       // ChatServer 类头文件
#include "../../../HttpServer/include/http/HttpRequest.h"  // HTTP 请求头文件
#include "../../../HttpServer/include/http/HttpResponse.h" // HTTP 响应头文件
#include "../../../HttpServer/include/http/HttpServer.h"   // HTTP 服务器头文件



using namespace http;  // 使用 http 命名空间


/**
 * ChatServer 构造函数
 * @param port 服务器端口号
 * @param name 服务器名称
 * @param option TCP 服务器选项
 */
ChatServer::ChatServer(int port,
    const std::string& name,
    muduo::net::TcpServer::Option option)
    : httpServer_(port, name, option)  // 初始化 HTTP 服务器
{
    initialize();  // 调用初始化方法
}

/**
 * 初始化服务器
 */
void ChatServer::initialize() {
    std::cout << "ChatServer initialize start  ! " << std::endl;
    // 初始化 MySQL 连接池
    http::MysqlUtil::init("tcp://127.0.0.1:3306", "root", "123456", "ChatHttpServer", 5);

    initializeSession();  // 初始化会话管理
    initializeMiddleware();  // 初始化中间件
    initializeRouter();  // 初始化路由
}

/**
 * 初始化聊天消息
 */
void ChatServer::initChatMessage() {
    std::cout << "initChatMessage start ! " << std::endl;
    readDataFromMySQL();  // 从 MySQL 读取历史消息
    std::cout << "initChatMessage success ! " << std::endl;
}

/**
 * 从 MySQL 读取数据
 */
void ChatServer::readDataFromMySQL() {
    // 构建 SQL 查询语句，获取聊天消息
    std::string sql = "SELECT id, username,session_id, is_user, content, ts FROM chat_message ORDER BY ts ASC, id ASC";

    sql::ResultSet* res;  // 结果集指针
    try {
        res = mysqlUtil_.executeQuery(sql);  // 执行查询
    } 
    catch (const std::exception& e) {
        std::cerr << "MySQL query failed: " << e.what() << std::endl;
        return;
    }

    // 遍历结果集
    while (res->next()) {
        long long user_id = 0;
        std::string session_id ;  
        std::string username, content;
        long long ts = 0;
        int is_user = 1;

        try {
            user_id    = res->getInt64("id");       
            session_id = res->getString("session_id");  
            username   = res->getString("username");
            content    = res->getString("content");
            ts         = res->getInt64("ts");
            is_user    = res->getInt("is_user");
        } 
        catch (const std::exception& e) {
            std::cerr << "Failed to read row: " << e.what() << std::endl;
            continue;  // 跳过当前行
        }

        // 获取用户的会话映射
        auto& userSessions = chatInformation[user_id];

        std::shared_ptr<AIHelper> helper;
        // 查找会话是否存在
        auto itSession = userSessions.find(session_id);
        if (itSession == userSessions.end()) {
            // 会话不存在，创建新的 AIHelper 实例
            helper = std::make_shared<AIHelper>();
            userSessions[session_id] = helper;
            // 将会话 ID 添加到用户的会话列表
            sessionsIdsMap[user_id].push_back(session_id);
        } else {
            // 会话存在，使用现有实例
            helper = itSession->second;
        }

        // 恢复消息到 AIHelper
        helper->restoreMessage(content, ts);
    }

    std::cout << "readDataFromMySQL finished" << std::endl;
}



/**
 * 设置服务器线程数
 * @param numThreads 线程数
 */
void ChatServer::setThreadNum(int numThreads) {
    httpServer_.setThreadNum(numThreads);  // 调用 HTTP 服务器的设置方法
}


/**
 * 启动服务器
 */
void ChatServer::start() {
    httpServer_.start();  // 调用 HTTP 服务器的启动方法
}


/**
 * 初始化路由
 */
void ChatServer::initializeRouter() {
    // 注册各种 HTTP 路由和对应的处理器
    httpServer_.Get("/", std::make_shared<ChatEntryHandler>(this));  // 根路径
    httpServer_.Get("/entry", std::make_shared<ChatEntryHandler>(this));  // 入口页面
    
    httpServer_.Post("/login", std::make_shared<ChatLoginHandler>(this));  // 登录
    
    httpServer_.Post("/register", std::make_shared<ChatRegisterHandler>(this));  // 注册
    
    httpServer_.Post("/user/logout", std::make_shared<ChatLogoutHandler>(this));  // 登出

    httpServer_.Get("/chat", std::make_shared<ChatHandler>(this));  // 聊天页面

    httpServer_.Post("/chat/send", std::make_shared<ChatSendHandler>(this));  // 发送消息
 
    httpServer_.Get("/menu", std::make_shared<AIMenuHandler>(this));  // AI 菜单
    
    httpServer_.Get("/upload", std::make_shared<AIUploadHandler>(this));  // 文件上传页面
   
    httpServer_.Post("/upload/send", std::make_shared<AIUploadSendHandler>(this));  // 上传文件并发送
    
    httpServer_.Post("/chat/history", std::make_shared<ChatHistoryHandler>(this));  // 获取历史消息

    
    httpServer_.Post("/chat/send-new-session", std::make_shared<ChatCreateAndSendHandler>(this));  // 创建新会话并发送消息
    httpServer_.Get("/chat/sessions", std::make_shared<ChatSessionsHandler>(this));  // 获取会话列表

    httpServer_.Post("/chat/tts", std::make_shared<ChatSpeechHandler>(this));  // 语音处理
}

/**
 * 初始化会话管理
 */
void ChatServer::initializeSession() {
    // 创建内存会话存储
    auto sessionStorage = std::make_unique<http::session::MemorySessionStorage>();
    // 创建会话管理器
    auto sessionManager = std::make_unique<http::session::SessionManager>(std::move(sessionStorage));
    // 设置会话管理器
    setSessionManager(std::move(sessionManager));
}

/**
 * 初始化中间件
 */
void ChatServer::initializeMiddleware() {
    // 创建 CORS 中间件，处理跨域请求
    auto corsMiddleware = std::make_shared<http::middleware::CorsMiddleware>();
    // 添加中间件到服务器
    httpServer_.addMiddleware(corsMiddleware);
}


/**
 * 打包 HTTP 响应
 * @param version HTTP 版本
 * @param statusCode HTTP 状态码
 * @param statusMsg HTTP 状态消息
 * @param close 是否关闭连接
 * @param contentType 内容类型
 * @param contentLen 内容长度
 * @param body 响应体
 * @param resp 响应对象指针
 */
void ChatServer::packageResp(const std::string& version,
    http::HttpResponse::HttpStatusCode statusCode,
    const std::string& statusMsg,
    bool close,
    const std::string& contentType,
    int contentLen,
    const std::string& body,
    http::HttpResponse* resp)
{
    // 检查响应对象是否为空
    if (resp == nullptr)
    {
        LOG_ERROR << "Response pointer is null";
        return;
    }

    try
    {
        // 设置响应属性
        resp->setVersion(version);
        resp->setStatusCode(statusCode);
        resp->setStatusMessage(statusMsg);
        resp->setCloseConnection(close);
        resp->setContentType(contentType);
        resp->setContentLength(contentLen);
        resp->setBody(body);

        LOG_INFO << "Response packaged successfully";
    }
    catch (const std::exception& e)
    {
        // 处理异常
        LOG_ERROR << "Error in packageResp: " << e.what();

        // 设置错误响应
        resp->setStatusCode(http::HttpResponse::k500InternalServerError);
        resp->setStatusMessage("Internal Server Error");
        resp->setCloseConnection(true);
    }
}
