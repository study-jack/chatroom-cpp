#include "client/view/view.hpp"

namespace chatroom {

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示连接成功信息
 * 参数：
 *   host 服务端主机地址
 *   port 服务端端口
 * 返回值：
 *   无
 */
void ClientView::show_connected(const std::string& host, int port)
{
    // TODO: 显示连接成功信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示连接失败信息
 * 参数：
 *   host 服务端主机地址
 *   port 服务端端口
 *   reason 失败原因
 * 返回值：
 *   无
 */
void ClientView::show_connection_failed(const std::string& host,
                                        int port,
                                        const std::string& reason)
{
    // TODO: 显示连接失败信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示与服务器断开连接信息
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_connection_lost()
{
    // TODO: 显示连接断开信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示登录提示
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_login_required()
{
    // TODO: 显示登录提示
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示登录成功信息
 * 参数：
 *   nickname 登录成功后的昵称
 * 返回值：
 *   无
 */
void ClientView::show_login_success(const std::string& nickname)
{
    // TODO: 显示登录成功信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示账号注册成功信息
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_register_success()
{
    // TODO: 显示注册成功信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示公共聊天消息
 * 参数：
 *   event 类型为 EVENT_CHAT 的服务端事件
 * 返回值：
 *   无
 */
void ClientView::show_chat(const Event& event)
{
    // TODO: 显示公共聊天消息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示私聊消息
 * 参数：
 *   event 类型为 EVENT_PRIVATE 的服务端事件
 * 返回值：
 *   无
 */
void ClientView::show_private(const Event& event)
{
    // TODO: 显示私聊消息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示系统通知
 * 参数：
 *   event 类型为 EVENT_SYSTEM 的服务端事件
 * 返回值：
 *   无
 */
void ClientView::show_system(const Event& event)
{
    // TODO: 显示系统通知
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示在线用户列表
 * 参数：
 *   event 类型为 EVENT_USER_LIST 的服务端事件
 * 返回值：
 *   无
 */
void ClientView::show_users(const Event& event)
{
    // TODO: 显示在线用户列表
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示错误信息
 * 参数：
 *   message 错误说明
 * 返回值：
 *   无
 */
void ClientView::show_error(const std::string& message)
{
    // TODO: 显示错误信息
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示服务端事件格式错误信息
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_protocol_error()
{
    // TODO: 显示协议错误
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示本地 /help 帮助内容
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_help()
{
    // TODO: 显示帮助内容
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示退出提示
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void ClientView::show_exit()
{
    // TODO: 显示退出提示
}

/*
 * 负责人：银翼
 * 功能：
 *   1. 显示当前提示符
 * 参数：
 *   logged_in 是否已登录
 * 返回值：
 *   无
 */
void ClientView::show_prompt(bool logged_in)
{
    // TODO: 显示提示符
}

}  // namespace chatroom
