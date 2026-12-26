#include "server/account/sqliteAccountService.hpp"

#include <sqlite3.h>

namespace chatroom
{

    const char *const KCreateTableSql = {
        "CREATE TABLE IF NOT EXISTS accounts ("
        "username TEXT PRIMARY KEY,"
        "password TEXT NOT NULL"
        ");"};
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
    SqliteAccountService::SqliteAccountService(const std::string &db_path)
        : db_path_(db_path),
                      db_(NULL)
    {
        sqlite3 *raw = NULL;
        if (sqlite3_open(db_path.c_str(), &raw) != SQLITE_OK)
        {
            if (raw != NULL)
                sqlite3_close(raw);
            return;
        }
        db_ = raw;
        if (sqlite3_exec(db_, KCreateTableSql, NULL, NULL, NULL) != SQLITE_OK)
        {
            sqlite3_close(db_);
            db_ = NULL;
        }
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
        if (db_ != NULL)
        {
            sqlite3_close(db_);
            db_ = NULL;
        }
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
    AccountResult SqliteAccountService::register_account(const std::string &username,
                                                         const std::string &password)
    {
        if (username.empty() || password.empty())
        {
            return ACCOUNT_INVALID_INPUT;
        }
        if (db_ == NULL)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        sqlite3_stmt *stmt = NULL;
        const char *sql = "INSERT INTO accounts(username, password) VALUES(?, ?)";
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE)
        {
            return ACCOUNT_OK;
        }
        if ((rc & 0xFF) == SQLITE_CONSTRAINT)
        {
            return ACCOUNT_USERNAME_TAKEN;
        }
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
    AccountResult SqliteAccountService::authenticate(const std::string &username,
                                                     const std::string &password)
    {
        if (db_ == NULL)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        if (username.empty() || password.empty())
        {
            return ACCOUNT_INVALID_CREDENTIALS;
        }
        sqlite3_stmt *stmt = NULL;
        const char *const sql = "SELECT password FROM accounts WHERE username=?";
        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, NULL) != SQLITE_OK)
        {
            return ACCOUNT_STORAGE_ERROR;
        }
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt);
        AccountResult result = ACCOUNT_INVALID_CREDENTIALS;
        if (rc == SQLITE_ROW)
        {
            const unsigned char *stored = sqlite3_column_text(stmt, 0);
            if (stored != NULL && password == reinterpret_cast<const char*>(stored))
            {
                result = ACCOUNT_OK;
            }
        }
        else if (rc != SQLITE_DONE)
        {
            result = ACCOUNT_STORAGE_ERROR;
        }
        sqlite3_finalize(stmt);
        return result;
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
    bool SqliteAccountService::username_exists(const std::string &username) const
    {
       if(db_==NULL){
        return false;
       }
       sqlite3_stmt *stmt=NULL;
       const char* const sql="SELECT 1 FROM accounts WHERE username=? LIMIT 1";
       if(sqlite3_prepare_v2(db_,sql,-1,&stmt,NULL)!=SQLITE_OK){
        return false;
       } 
       sqlite3_bind_text(stmt,1,username.c_str(),-1,SQLITE_TRANSIENT);
       bool exists=(sqlite3_step(stmt)==SQLITE_ROW);
       sqlite3_finalize(stmt);
        return exists;
    }

} // namespace chatroom
