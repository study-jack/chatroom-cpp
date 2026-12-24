#ifndef CHATROOM_SERVER_ACCOUNT_ACCOUNT_SERVICE_HPP
#define CHATROOM_SERVER_ACCOUNT_ACCOUNT_SERVICE_HPP

#include <string>

namespace chatroom {

// 账号操作结果
enum AccountResult {
    ACCOUNT_OK = 0,
    ACCOUNT_USERNAME_TAKEN,
    ACCOUNT_INVALID_CREDENTIALS,
    ACCOUNT_INVALID_INPUT,
    ACCOUNT_STORAGE_ERROR
};

// 账号服务接口；V1.0 由 SQLite 实现
class AccountService {
public:
    virtual ~AccountService();

    // 注册账号
    virtual AccountResult register_account(const std::string& username,
                                           const std::string& password) = 0;

    // 校验账号密码
    virtual AccountResult authenticate(const std::string& username,
                                       const std::string& password) = 0;

    // 查询用户名是否存在
    virtual bool username_exists(const std::string& username) const = 0;
};

}  // namespace chatroom

#endif
