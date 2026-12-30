#ifndef CHATROOM_SERVER_SESSION_SESSION_HPP
#define CHATROOM_SERVER_SESSION_SESSION_HPP

#include <string>
#include <queue>
#include <stdint.h>

namespace chatroom {

class Server;
// 一个 TCP 连接对应的会话
class Session {
    friend class Server;
public:
    explicit Session(int fd);

    int fd() const;
    bool is_logged_in() const;
    const std::string& nickname() const;

    void set_logged_in(const std::string& nickname);
    void clear_login();

private:
    int fd_;
    bool logged_in_;
    std::string nickname_;

    //网络状态管理
    uint64_t id_;                  // 唯一连接编号
    std::string inbuf_;            // 输入缓冲区
    std::queue<std::string> reqs_; // 完整请求队列
    bool busy_;                    // 是否已有工作线程在处理
};

}  // namespace chatroom

#endif
