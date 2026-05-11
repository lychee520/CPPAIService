#pragma once

#include <atomic>          // 包含原子操作头文件
#include <memory>          // 包含智能指针头文件
#include <tuple>           // 包含元组头文件
#include <unordered_map>   // 包含无序映射头文件
#include <mutex>           // 包含互斥锁头文件
#include <cstdlib>         // 包含标准库头文件
#include <ctime>           // 包含时间头文件
#include <iostream>        // 包含输入输出流头文件
#include <string>          // 包含字符串头文件
#include <vector>          // 包含向量头文件


#include "../../../HttpServer/include/http/HttpServer.h"  // 包含 HTTP 服务器头文件
#include "../../../HttpServer/include/utils/MysqlUtil.h"  // 包含 MySQL 工具类头文件
#include "../../../HttpServer/include/utils/FileUtil.h"   // 包含文件工具类头文件
#include "../../../HttpServer/include/utils/JsonUtil.h"   // 包含 JSON 工具类头文件
#include"AIUtil/AISpeechProcessor.h"  // 包含语音处理器头文件
#include"AIUtil/AIHelper.h"           // 包含 AI 助手头文件
#include"AIUtil/ImageRecognizer.h"     // 包含图像识别器头文件
#include"AIUtil/base64.h"             // 包含 Base64 编码头文件
#include"AIUtil/MQManager.h"           // 包含消息队列管理器头文件


// 前向声明各种处理器类
class ChatLoginHandler;      // 登录处理器
class ChatRegisterHandler;   // 注册处理器
class ChatLogoutHandler;     // 登出处理器
class ChatHandler;           // 聊天页面处理器
class ChatEntryHandler;      // 入口页面处理器
class ChatSendHandler;       // 发送消息处理器
class ChatHistoryHandler;    // 历史消息处理器

class AIMenuHandler;         // AI 菜单处理器
class AIUploadHandler;       // AI 上传处理器
class AIUploadSendHandler;   // AI 上传发送处理器

class ChatCreateAndSendHandler;  // 创建会话并发送消息处理器
class ChatSessionsHandler;       // 会话列表处理器
class ChatSpeechHandler;         // 语音处理器

/**
 * ChatServer 类
 * 负责管理 HTTP 服务器，处理用户请求，管理聊天会话和 AI 交互
 */
class ChatServer {
public:
	/**
	 * 构造函数
	 * @param port 服务器端口号
	 * @param name 服务器名称
	 * @param option TCP 服务器选项，默认不重用端口
	 */
	ChatServer(int port,
		const std::string& name,
		muduo::net::TcpServer::Option option = muduo::net::TcpServer::kNoReusePort);

	/**
	 * 设置服务器线程数
	 * @param numThreads 线程数
	 */
	void setThreadNum(int numThreads);
	
	/**
	 * 启动服务器
	 */
	void start();
	
	/**
	 * 初始化聊天消息，从数据库加载历史记录
	 */
	void initChatMessage();
	
private:
	// 声明各种处理器为友元类，以便它们可以访问私有成员
	friend class ChatLoginHandler;
	friend class ChatRegisterHandler;
	friend  ChatLogoutHandler;
	friend class ChatHandler;
	friend class ChatEntryHandler;
	friend class ChatSendHandler;
	friend class AIMenuHandler;
	friend class AIUploadHandler;
	friend class AIUploadSendHandler;
	friend class ChatHistoryHandler;

	friend class ChatCreateAndSendHandler;
	friend class ChatSessionsHandler;
	friend class ChatSpeechHandler;

private:
	/**
	 * 初始化服务器
	 */
	void initialize();
	
	/**
	 * 初始化会话管理
	 */
	void initializeSession();
	
	/**
	 * 初始化路由
	 */
	void initializeRouter();
	
	/**
	 * 初始化中间件
	 */
	void initializeMiddleware();
	
	/**
	 * 从 MySQL 读取数据
	 */
	void readDataFromMySQL();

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
	void packageResp(const std::string& version, http::HttpResponse::HttpStatusCode statusCode,
		const std::string& statusMsg, bool close, const std::string& contentType,
		int contentLen, const std::string& body, http::HttpResponse* resp);

	/**
	 * 设置会话管理器
	 * @param manager 会话管理器智能指针
	 */
	void setSessionManager(std::unique_ptr<http::session::SessionManager> manager)
	{
		httpServer_.setSessionManager(std::move(manager));
	}
	
	/**
	 * 获取会话管理器
	 * @return 会话管理器指针
	 */
	http::session::SessionManager* getSessionManager() const
	{
		return httpServer_.getSessionManager();
	}

	http::HttpServer	httpServer_;  // HTTP 服务器实例

	http::MysqlUtil		mysqlUtil_;  // MySQL 工具类实例

	std::unordered_map<int, bool>	onlineUsers_;  // 在线用户映射，键为用户 ID，值为在线状态
	std::mutex	mutexForOnlineUsers_;  // 在线用户映射的互斥锁

	// 聊天信息映射，键为用户 ID，值为该用户的会话映射（会话 ID 到 AIHelper 实例）
	std::unordered_map<int, std::unordered_map<std::string,std::shared_ptr<AIHelper> > > chatInformation;
	std::mutex	mutexForChatInformation;  // 聊天信息映射的互斥锁

	// 图像识别器映射，键为用户 ID，值为图像识别器实例
	std::unordered_map<int, std::shared_ptr<ImageRecognizer> > ImageRecognizerMap;
	std::mutex	mutexForImageRecognizerMap;  // 图像识别器映射的互斥锁

	// 会话 ID 映射，键为用户 ID，值为该用户的会话 ID 列表
	std::unordered_map<int,std::vector<std::string> > sessionsIdsMap;
	std::mutex mutexForSessionsId;  // 会话 ID 映射的互斥锁

};

