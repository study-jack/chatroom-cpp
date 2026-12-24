#ifndef CHATROOM_SERVER_VIEW_VIEW_HPP
#define CHATROOM_SERVER_VIEW_VIEW_HPP

#include <string>

namespace chatroom {

// 服务端控制台视图，只负责服务端自身的状态输出
class ServerView {
public:
    void show_startup(int port);
    void show_shutdown();
    void show_client_connected(int fd);
    void show_client_disconnected(int fd);
    void show_error(const std::string& message);
    void show_info(const std::string& message);
};

}  // namespace chatroom

#endif
