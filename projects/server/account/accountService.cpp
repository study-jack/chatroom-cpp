#include "server/account/accountService.hpp"

namespace chatroom {

/*
 * 负责人：permanent
 * 功能：
 *   1. 账号服务虚析构函数，保证派生类资源可以正确释放
 * 参数：
 *   无
 * 返回值：
 *   无
 */
AccountService::~AccountService()
{
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 注册账号
 * 参数：
 *   username 待注册用户名
 *   password 待注册密码
 * 返回值：
 *   ACCOUNT_OK 表示成功；ACCOUNT_USERNAME_TAKEN 表示用户名已存在；
 *   ACCOUNT_INVALID_INPUT 表示输入不合法；
 *   ACCOUNT_STORAGE_ERROR 表示存储失败
 */
AccountResult AccountService::register_account(const std::string& username,
                                               const std::string& password)
{
    // TODO: 由具体账号服务实现
    return ACCOUNT_STORAGE_ERROR;
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 校验账号密码
 * 参数：
 *   username 用户名
 *   password 密码
 * 返回值：
 *   ACCOUNT_OK 表示认证成功；
 *   ACCOUNT_INVALID_CREDENTIALS 表示账号或密码错误；
 *   ACCOUNT_STORAGE_ERROR 表示存储访问失败
 */
AccountResult AccountService::authenticate(const std::string& username,
                                           const std::string& password)
{
    // TODO: 由具体账号服务实现
    return ACCOUNT_STORAGE_ERROR;
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 查询用户名是否存在
 * 参数：
 *   username 待查询用户名
 * 返回值：
 *   存在返回 true，否则返回 false
 */
bool AccountService::username_exists(const std::string& username) const
{
    // TODO: 由具体账号服务实现
    return false;
}

}  // namespace chatroom
