#include "../include/handlers/ChatEntryHandler.h"  // 包含 ChatEntryHandler 类的头文件



/**
 * 处理根路径请求，返回入口页面
 * @param req HTTP 请求
 * @param resp HTTP 响应
 */
void ChatEntryHandler::handle(const http::HttpRequest& req, http::HttpResponse* resp)
{
    // 构建入口页面文件路径
    std::string reqFile;
    reqFile.append("../AIApps/ChatServer/resource/entry.html");
    
    // 创建文件操作对象
    FileUtil fileOperater(reqFile);
    
    // 检查文件是否存在
    if (!fileOperater.isValid())
    {
        LOG_WARN << reqFile << " not exist";
        fileOperater.resetDefaultFile(); // 404 NOT FOUND
    }

    // 读取文件内容
    std::vector<char> buffer(fileOperater.size());
    fileOperater.readFile(buffer); 
    std::string bufStr = std::string(buffer.data(), buffer.size());

    // 设置响应
    resp->setStatusLine(req.getVersion(), http::HttpResponse::k200Ok, "OK");
    resp->setCloseConnection(false);
    resp->setContentType("text/html");
    resp->setContentLength(bufStr.size());
    resp->setBody(bufStr);
}
