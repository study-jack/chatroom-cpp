#ifndef CHATROOM_CLIENT_VIEW_VIEW_HPP
#define CHATROOM_CLIENT_VIEW_VIEW_HPP

#include <string>

#include "common/message.hpp"

namespace chatroom {

// 客户端终端视图，只负责输出提示与消息
class ClientView {
public:
    void show_connected(const std::string& host, int port);
    void show_connection_failed(const std::string& host,
                                int port,
                                const std::string& reason);
    void show_connection_lost();
    void show_login_required();

    // 游客或账号登录成功
    void show_login_success(const std::string& nickname);

    // SQLite 账号注册成功
    void show_register_success();

    void show_chat(const Event& event);
    void show_private(const Event& event);
    void show_system(const Event& event);
    void show_users(const Event& event);
    void show_error(const std::string& message);
    void show_protocol_error();
    void show_help();
    void show_exit();
    void show_prompt(bool logged_in);
};

}  // namespace chatroom

#endif
