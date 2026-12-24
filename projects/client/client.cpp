#include "client/client.hpp"

#include <stdlib.h>

namespace chatroom {

/*
 * 负责人：干
 * 功能：
 *   1. 保存服务端地址和端口
 * 参数：
 *   host 服务端主机地址，默认 127.0.0.1
 *   port 服务端端口，默认 8888
 * 返回值：
 *   无
 */
Client::Client(std::string host, int port)
    : host_(host),
      port_(port),
      fd_(-1),
      running_(false),
      logged_in_(false)
{
    // TODO: 初始化 pthread_mutex_t output_mutex_
}

/*
 * 负责人：干
 * 功能：
 *   1. 释放客户端占用的资源
 * 参数：
 *   无
 * 返回值：
 *   无
 */
Client::~Client()
{
    // TODO: 销毁 pthread_mutex_t output_mutex_
}

/*
 * 负责人：干
 * 功能：
 *   1. 连接服务端并进入交互循环
 * 参数：
 *   无
 * 返回值：
 *   连接失败返回非 0；正常结束返回 0
 */
int Client::run()
{
    // TODO: 连接服务端并启动交互
    return 0;
}

/*
 * 负责人：干
 * 功能：
 *   1. 请求客户端停止运行
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::stop()
{
    // TODO: 设置停止标志
}

/*
 * 负责人：干
 * 功能：
 *   1. 建立 TCP 连接
 * 参数：
 *   error 失败时写入错误原因
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Client::connect_to_server(std::string& error)
{
    // TODO: 建立 TCP 连接
    return false;
}

/*
 * 负责人：干
 * 功能：
 *   1. 主线程输入循环
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::input_loop()
{
    // TODO: 读取终端输入并发送
}

/*
 * 负责人：干
 * 功能：
 *   1. 接收线程循环，读取并处理服务端事件
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::receive_loop()
{
    // TODO: 读取服务端事件
}

/*
 * 负责人：干
 * 功能：
 *   1. 处理一条服务端事件
 * 参数：
 *   event 解析后的服务端事件
 * 返回值：
 *   无
 */
void Client::handle_event(const Event& event)
{
    // TODO: 处理服务端事件
}

/*
 * 负责人：干
 * 功能：
 *   1. 向服务端发送一行用户输入
 * 参数：
 *   line 要发送的用户输入
 * 返回值：
 *   发送成功返回 true，失败返回 false
 */
bool Client::send_user_line(const std::string& line)
{
    // TODO: 发送一行用户输入
    return false;
}

/*
 * 负责人：干
 * 功能：
 *   1. 输出断开提示并结束客户端
 * 参数：
 *   message 断开原因
 * 返回值：
 *   无
 */
void Client::disconnect_and_exit(const std::string& message)
{
    // TODO: 输出断开原因并清理资源
    abort();
}

}  // namespace chatroom
