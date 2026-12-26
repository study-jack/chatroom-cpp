#include "common/message.hpp"

namespace chatroom {

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 解析一行客户端请求
 *   2. 支持游客昵称登录、账号注册、账号登录、公聊、私聊和在线列表
 * 参数：
 *   line 不含换行符的客户端请求文本
 *   request 解析成功时写入请求内容
 *   error_code 解析失败时写入错误码
 * 返回值：
 *   成功返回 true；失败返回 false
 */
bool parse_client_request(const std::string& line,
                          Request& request,
                          std::string& error_code)
{
    // TODO: 解析客户端请求
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 将服务端事件编码成一行文本
 * 参数：
 *   event 要编码的服务端事件
 * 返回值：
 *   不含换行符的事件文本
 */
std::string encode_event(const Event& event)
{
    // TODO: 编码服务端事件
    return std::string();
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 解析一行服务端事件，供客户端使用
 * 参数：
 *   line 不含换行符的服务端事件文本
 *   event 解析成功时写入事件内容
 * 返回值：
 *   成功返回 true；格式不合法返回 false
 */
bool parse_server_event(const std::string& line, Event& event)
{
    // TODO: 解析服务端事件
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 从 socket 读取一整行，并去除行尾
 * 参数：
 *   fd 已连接的 socket 描述符
 *   line 成功时写入读取到的行内容
 * 返回值：
 *   读取结果，取值见 LineReadResult
 */
LineReadResult read_line(int fd, std::string& line)
{
    // TODO: 按行读取 socket
    return LINE_ERROR;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 向 socket 写入一行，并追加换行符
 * 参数：
 *   fd 已连接的 socket 描述符
 *   line 要写入的内容
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool write_line(int fd, const std::string& line)
{
    // TODO: 向 socket 写入一行
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查文本是否为合法 UTF8
 * 参数：
 *   text 待检查文本
 * 返回值：
 *   合法返回 true，否则返回 false
 */
bool is_valid_utf8(const std::string& text)
{
    // TODO: 校验 UTF8
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查昵称是否符合协议规则
 * 参数：
 *   nickname 待检查昵称
 * 返回值：
 *   合法返回 true，否则返回 false
 */
bool is_valid_nickname(const std::string& nickname)
{
    // TODO: 校验昵称
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查聊天正文是否符合协议规则
 * 参数：
 *   message 待检查正文
 * 返回值：
 *   合法返回 true，否则返回 false
 */
bool is_valid_message(const std::string& message)
{
    // TODO: 校验正文
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 获取服务端本地时间
 * 参数：
 *   无
 * 返回值：
 *   HH:MM:SS 格式的时间字符串
 */
std::string current_time_hhmmss()
{
    // TODO: 生成 HH:MM:SS 时间
    return std::string();
}

}  // namespace chatroom
