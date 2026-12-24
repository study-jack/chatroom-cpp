#include "server/account/sqliteAccountService.hpp"

#include <sqlite3.h>

namespace chatroom {

/*
 * 负责人：permanent
 * 功能：
 *   1. 保存 SQLite 数据库路径
 *   2. 实现阶段在这里打开数据库并建立账号表
 * 参数：
 *   db_path SQLite 数据库文件路径
 * 返回值：
 *   无
 */
SqliteAccountService::SqliteAccountService(const std::string& db_path)
    : db_path_(db_path),
      db_(NULL)
{
    // TODO: 使用 sqlite3_open 打开数据库并初始化账号表
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 关闭 SQLite 数据库连接
 * 参数：
 *   无
 * 返回值：
 *   无
 */
SqliteAccountService::~SqliteAccountService()
{
    // TODO: 使用 sqlite3_close 关闭数据库
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 向 SQLite 账号表写入新账号
 * 参数：
 *   username 待注册用户名
 *   password 待注册密码
 * 返回值：
 *   ACCOUNT_OK 表示成功；ACCOUNT_USERNAME_TAKEN 表示用户名已存在；
 *   ACCOUNT_INVALID_INPUT 表示输入不合法；
 *   ACCOUNT_STORAGE_ERROR 表示 SQLite 操作失败
 */
AccountResult SqliteAccountService::register_account(const std::string& username,
                                                     const std::string& password)
{
    // TODO: 使用 sqlite3 语句注册账号
    return ACCOUNT_STORAGE_ERROR;
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 查询 SQLite 账号表并校验密码
 * 参数：
 *   username 用户名
 *   password 密码
 * 返回值：
 *   ACCOUNT_OK 表示认证成功；
 *   ACCOUNT_INVALID_CREDENTIALS 表示账号或密码错误；
 *   ACCOUNT_STORAGE_ERROR 表示 SQLite 操作失败
 */
AccountResult SqliteAccountService::authenticate(const std::string& username,
                                                 const std::string& password)
{
    // TODO: 使用 sqlite3 查询账号
    return ACCOUNT_STORAGE_ERROR;
}

/*
 * 负责人：permanent
 * 功能：
 *   1. 查询 SQLite 账号表中是否存在该用户名
 * 参数：
 *   username 待查询用户名
 * 返回值：
 *   存在返回 true，否则返回 false
 */
bool SqliteAccountService::username_exists(const std::string& username) const
{
    // TODO: 使用 sqlite3 查询用户名
    return false;
}

}  // namespace chatroom
