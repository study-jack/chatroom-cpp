#include "client/view/view.hpp"

#include<iostream>
#include <cstddef>
using namespace std;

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
    cout << "已连接到服务端 " << host << ":" << port << endl;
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
void ClientView::show_connection_failed(const std::string& host,int port,const std::string& reason)
{
    cerr << "连接服务端失败 " << host << ":" << port << ", 原因：" << reason << endl;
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
    cerr << "与服务端的连接已断开....." << endl;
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
    cout << "请先登录...." << endl;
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
    cout << "登录成功，欢迎 " << nickname << endl;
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
    cout << "注册成功" << endl;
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
    cout << "[公聊] :" << event.timestamp << " " << event.from << "：" << event.text << endl;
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
    cout << "[私聊] :" << event.timestamp << " " << event.from << " -> " << event.to << " :" << event.text << endl;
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
    cout << "[系统] :" << event.timestamp << " " << event.text << endl;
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
    cout << "[在线用户] :" << event.users.size() << " 人" << endl;

    for (std::size_t i = 0; i < event.users.size(); ++i)
        cout << " - " << event.users[i] << endl;
    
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
    cerr << "[错误] :" << message << endl;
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
    show_error("收到的消息格式有误");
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
    cout << "可用命令" << endl;
    cout << "  /login 昵称 - 游客登录" << endl;
    cout << "  /register 账号 密码 - 注册账号" << endl;
    cout << "  /login 账号 密码 - 登录账号" << endl;
    cout << "  直接输入文字或 /say 消息 - 发送公聊" << endl;
    cout << "  /msg 昵称 消息 - 发送私聊" << endl;
    cout << "  /users - 查看在线用户" << endl;
    cout << "  /help - 查看帮助" << endl;
    cout << "  /quit - 退出聊天室" << endl;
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
    cout << "已退出聊天室" << endl;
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
    if (logged_in)
        cout << "[大厅] >> ";
    else
        cout << "[未登录] >> ";

    cout << flush;      //刷新缓存区
}

}  // namespace chatroom
