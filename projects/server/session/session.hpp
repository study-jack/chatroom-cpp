#ifndef CHATROOM_SERVER_SESSION_SESSION_HPP
#define CHATROOM_SERVER_SESSION_SESSION_HPP

#include <string>

namespace chatroom {

// 一个 TCP 连接对应的会话
class Session {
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
};

}  // namespace chatroom

#endif
