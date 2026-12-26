#ifndef CHATROOM_SERVER_ONLINE_REGISTRY_ONLINE_REGISTRY_HPP
#define CHATROOM_SERVER_ONLINE_REGISTRY_ONLINE_REGISTRY_HPP

#include <stddef.h>
#include <map>
#include <string>
#include <vector>

#include "server/session/session.hpp"

namespace chatroom {

// 已登录用户表，按昵称索引 Session；自身不加锁
class OnlineRegistry {
public:
    bool add(const std::string& nickname, Session* session);
    bool remove(const std::string& nickname);

    Session* find(const std::string& nickname) const;
    bool contains(const std::string& nickname) const;

    std::vector<std::string> nicknames() const;
    size_t size() const;

private:
    std::map<std::string, Session*> sessions_;
};

}  // namespace chatroom

#endif
