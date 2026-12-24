#include "server/onlineregistry/onlineRegistry.hpp"

namespace chatroom {

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 添加在线用户
 * 参数：
 *   nickname 在线昵称
 *   session 对应的会话指针
 * 返回值：
 *   添加成功返回 true；昵称已存在或 session 为空返回 false
 */
bool OnlineRegistry::add(const std::string& nickname, Session* session)
{
    // TODO: 添加在线用户
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 移除在线用户
 * 参数：
 *   nickname 要移除的昵称
 * 返回值：
 *   确实移除返回 true，否则返回 false
 */
bool OnlineRegistry::remove(const std::string& nickname)
{
    // TODO: 移除在线用户
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 根据昵称查找在线用户
 * 参数：
 *   nickname 要查找的昵称
 * 返回值：
 *   找到返回 Session 指针；不存在返回 NULL
 */
Session* OnlineRegistry::find(const std::string& nickname) const
{
    // TODO: 查找在线用户
    return NULL;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 判断昵称是否在线
 * 参数：
 *   nickname 待检查昵称
 * 返回值：
 *   在线返回 true，否则返回 false
 */
bool OnlineRegistry::contains(const std::string& nickname) const
{
    // TODO: 判断昵称是否在线
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 获取按昵称升序排列的在线用户列表
 * 参数：
 *   无
 * 返回值：
 *   在线昵称列表
 */
std::vector<std::string> OnlineRegistry::nicknames() const
{
    // TODO: 获取在线昵称列表
    return std::vector<std::string>();
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 获取当前在线用户数量
 * 参数：
 *   无
 * 返回值：
 *   在线用户数量
 */
size_t OnlineRegistry::size() const
{
    // TODO: 获取在线用户数量
    return 0;
}

}  // namespace chatroom
