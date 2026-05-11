#include "../include/handlers/ChatRegisterHandler.h"  // 包含 ChatRegisterHandler 类的头文件


/**
 * 处理注册请求
 * @param req HTTP 请求
 * @param resp HTTP 响应
 */
void ChatRegisterHandler::handle(const http::HttpRequest& req, http::HttpResponse* resp)
{
    // 解析请求体 JSON
    json parsed = json::parse(req.getBody());
    std::string username = parsed["username"];
    std::string password = parsed["password"];

    // 插入用户
    int userId = insertUser(username, password);
    if (userId != -1)
    {
        // 构建成功响应
        json successResp;
        successResp["status"] = "success";
        successResp["message"] = "Register successful";
        successResp["userId"] = userId;
        std::string successBody = successResp.dump(4);

        resp->setStatusLine(req.getVersion(), http::HttpResponse::k200Ok, "OK");
        resp->setCloseConnection(false);
        resp->setContentType("application/json");
        resp->setContentLength(successBody.size());
        resp->setBody(successBody);
    }
    else
    {
        // 构建失败响应（用户名已存在）
        json failureResp;
        failureResp["status"] = "error";
        failureResp["message"] = "username already exists";
        std::string failureBody = failureResp.dump(4);

        resp->setStatusLine(req.getVersion(), http::HttpResponse::k409Conflict, "Conflict");
        resp->setCloseConnection(false);
        resp->setContentType("application/json");
        resp->setContentLength(failureBody.size());
        resp->setBody(failureBody);
    }
}

/**
 * 插入用户
 * @param username 用户名
 * @param password 密码
 * @return 用户 ID，-1 表示失败
 */
int ChatRegisterHandler::insertUser(const std::string& username, const std::string& password)
{
    // 检查用户是否已存在
    if (!isUserExist(username))
    {
        // 插入用户
        std::string sql = "INSERT INTO users (username, password) VALUES ('" + username + "', '" + password + "')";
        mysqlUtil_.executeUpdate(sql);
        
        // 查询新插入用户的 ID
        std::string sql2 = "SELECT id FROM users WHERE username = '" + username + "'";
        auto res = mysqlUtil_.executeQuery(sql2);
        if (res->next())
        {
            return res->getInt("id");
        }
    }
    return -1;
}

/**
 * 检查用户是否存在
 * @param username 用户名
 * @return 是否存在
 */
bool ChatRegisterHandler::isUserExist(const std::string& username)
{
    // 构建 SQL 查询
    std::string sql = "SELECT id FROM users WHERE username = '" + username + "'";
    // 执行查询
    auto res = mysqlUtil_.executeQuery(sql);
    if (res->next())
    {
        return true;
    }
    return false;
}