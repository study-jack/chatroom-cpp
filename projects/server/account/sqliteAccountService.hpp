#ifndef CHATROOM_SERVER_ACCOUNT_SQLITE_ACCOUNT_SERVICE_HPP
#define CHATROOM_SERVER_ACCOUNT_SQLITE_ACCOUNT_SERVICE_HPP

#include <string>

#include "server/account/accountService.hpp"

struct sqlite3;

namespace chatroom {

// V1.0 的 SQLite 账号服务
class SqliteAccountService : public AccountService {
public:
    // db_path 为 SQLite 数据库文件路径
    explicit SqliteAccountService(const std::string& db_path);
    virtual ~SqliteAccountService();

    virtual AccountResult register_account(const std::string& username,
                                           const std::string& password);
    virtual AccountResult authenticate(const std::string& username,
                                       const std::string& password);
    virtual bool username_exists(const std::string& username) const;

private:
    SqliteAccountService(const SqliteAccountService&);
    SqliteAccountService& operator=(const SqliteAccountService&);

    std::string db_path_;
    sqlite3* db_;
};

}  // namespace chatroom

#endif
