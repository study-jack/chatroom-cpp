#include "server/view/view.hpp"

#include<iostream>

using namespace std;

namespace chatroom {

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示监听启动信息
 * 参数：
 *   port 服务端监听端口
 * 返回值：
 *   无
 */
void ServerView::show_startup(int port)
{
    cout << "服务端已启动,监听端口:" << port << endl;
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示正常停止信息
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ServerView::show_shutdown()
{
    cout << "服务端已停止\n";
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示新连接接入信息
 * 参数：
 *   fd 新连接的 socket 描述符
 * 返回值：
 *   无
 */
void ServerView::show_client_connected(int fd)
{
    cout << "客户端已连接，fd=" << fd << endl;
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示连接断开信息
 * 参数：
 *   fd 断开连接的 socket 描述符
 * 返回值：
 *   无
 */
void ServerView::show_client_disconnected(int fd)
{
    cout << "客户端已断开，fd=" << fd << endl;
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示服务端错误信息
 * 参数：
 *   message 错误说明
 * 返回值：
 *   无
 */
void ServerView::show_error(const std::string& message)
{
    cerr << "错误:" << message << endl;
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示普通运行信息
 * 参数：
 *   message 信息内容
 * 返回值：
 *   无
 */
void ServerView::show_info(const std::string& message)
{
    cout << "信息:" << message << endl;
}

}  // namespace chatroom
