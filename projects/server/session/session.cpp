#include "server/session/session.hpp"

namespace chatroom {

/*
 * 负责人：段
 * 功能：
 *   1. 保存 socket 描述符，初始化未登录状态
 * 参数：
 *   fd 该会话对应的 socket 描述符
 * 返回值：
 *   无
 */
Session::Session(int fd)
    : fd_(fd),
      logged_in_(false),
      id_(0),
      busy_(false)
{
}

/*
 * 负责人：段
 * 功能：
 *   1. 获取底层 socket 描述符
 * 参数：
 *   无
 * 返回值：
 *   socket 描述符
 */
int Session::fd() const
{
    return fd_;
}

/*
 * 负责人：段
 * 功能：
 *   1. 查询会话是否已经完成登录
 * 参数：
 *   无
 * 返回值：
 *   已登录返回 true，否则返回 false
 */
bool Session::is_logged_in() const
{
    return logged_in_;
}

/*
 * 负责人：段
 * 功能：
 *   1. 获取当前昵称
 * 参数：
 *   无
 * 返回值：
 *   昵称常量引用；未登录时为空字符串
 */
const std::string& Session::nickname() const
{
    return nickname_;
}

/*
 * 负责人：段
 * 功能：
 *   1. 标记登录成功并保存昵称
 * 参数：
 *   nickname 登录后的昵称
 * 返回值：
 *   无
 */
void Session::set_logged_in(const std::string& nickname)
{
    // TODO: 保存登录状态和昵称
    logged_in_ = true;
    nickname_ = nickname;
}

/*
 * 负责人：段
 * 功能：
 *   1. 清除登录状态和昵称
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Session::clear_login()
{
    // TODO: 清除登录状态和昵称
    logged_in_ = false;
    nickname_.clear();
}

}  // namespace chatroom
