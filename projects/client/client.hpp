#ifndef CHATROOM_CLIENT_CLIENT_HPP
#define CHATROOM_CLIENT_CLIENT_HPP

#include <pthread.h>
#include <string>

#include "client/view/view.hpp"
#include "common/message.hpp"

namespace chatroom {

// V1.0 终端客户端
// 主线程负责输入和发送，pthread 接收线程负责读取服务端事件
class Client {
public:
    explicit Client(std::string host = "127.0.0.1", int port = 8888);
    ~Client();

    int run();
    void stop();

private:
    Client(const Client&);
    Client& operator=(const Client&);

    bool connect_to_server(std::string& error);
    void input_loop();
    void receive_loop();
    void handle_event(const Event& event);
    bool send_user_line(const std::string& line);
    void disconnect_and_exit(const std::string& message);

    std::string host_;
    int port_;
    int fd_;
    volatile bool running_;

    pthread_mutex_t output_mutex_;
    bool logged_in_;
    ClientView view_;

    pthread_t receiver_thread_;
};

}  // namespace chatroom

#endif
