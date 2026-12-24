#include "server/view/view.hpp"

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
    // TODO: 显示启动信息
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
    // TODO: 显示停止信息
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
    // TODO: 显示连接信息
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
    // TODO: 显示断开信息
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
    // TODO: 显示错误信息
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
    // TODO: 显示普通信息
}

}  // namespace chatroom
