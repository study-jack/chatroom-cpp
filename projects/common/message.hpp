#ifndef CHATROOM_COMMON_MESSAGE_HPP
#define CHATROOM_COMMON_MESSAGE_HPP

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace chatroom {

// 协议限制
static const size_t kMaxLineBytes = 4096;
static const size_t kMaxNicknameBytes = 32;
static const size_t kMaxMessageBytes = 1024;

// 错误码
namespace error_code {
static const char* const kNotLoggedIn = "E_NOT_LOGGED_IN";
static const char* const kAlreadyLoggedIn = "E_ALREADY_LOGGED_IN";
static const char* const kNicknameInvalid = "E_NICK_INVALID";
static const char* const kNicknameTaken = "E_NICK_TAKEN";
static const char* const kUnknownCommand = "E_UNKNOWN_COMMAND";
static const char* const kBadParams = "E_BAD_PARAMS";
static const char* const kMessageEmpty = "E_MESSAGE_EMPTY";
static const char* const kMessageTooLong = "E_MESSAGE_TOO_LONG";
static const char* const kInvalidUtf8 = "E_INVALID_UTF8";
static const char* const kTargetSelf = "E_TARGET_SELF";
static const char* const kTargetOffline = "E_TARGET_OFFLINE";
static const char* const kLineTooLong = "E_LINE_TOO_LONG";
static const char* const kInternal = "E_INTERNAL";
static const char* const kAccountInvalidInput = "E_ACCOUNT_INVALID_INPUT";
static const char* const kAccountUsernameTaken = "E_ACCOUNT_USERNAME_TAKEN";
static const char* const kAccountLoginFailed = "E_ACCOUNT_LOGIN_FAILED";
static const char* const kAccountUnavailable = "E_ACCOUNT_UNAVAILABLE";
static const char* const kAccountStorageError = "E_ACCOUNT_STORAGE_ERROR";
}

// 客户端请求
enum RequestType {
    REQUEST_INVALID = 0,
    REQUEST_PUBLIC_CHAT,
    REQUEST_LOGIN,
    REQUEST_SAY,
    REQUEST_MSG,
    REQUEST_USERS,
    REQUEST_REGISTER,
    REQUEST_ACCOUNT_LOGIN
};

struct Request {
    RequestType type;
    std::string nickname;
    std::string username;
    std::string password;
    std::string target;
    std::string text;
};

// 服务端事件
enum EventType {
    EVENT_ERROR = 0,
    EVENT_LOGIN_OK,
    EVENT_REGISTER_OK,
    EVENT_CHAT,
    EVENT_PRIVATE,
    EVENT_USER_LIST,
    EVENT_SYSTEM
};

struct Event {
    EventType type;
    uint64_t id;
    std::string timestamp;
    std::string nickname;
    std::string from;
    std::string to;
    std::vector<std::string> users;
    std::string code;
    std::string text;
};

// 按行读取结果
enum LineReadResult {
    LINE_OK = 0,
    LINE_CLOSED,
    LINE_ERROR,
    LINE_TOO_LONG
};

// 解析客户端请求；成功返回 true，失败返回 false 并写入 error_code
bool parse_client_request(const std::string& line,
                          Request& request,
                          std::string& error_code);

// 将服务端事件编码为一行文本
std::string encode_event(const Event& event);

// 解析服务端事件；成功返回 true
bool parse_server_event(const std::string& line, Event& event);

// 从 socket 读取一行
LineReadResult read_line(int fd, std::string& line);

// 向 socket 写入一行
bool write_line(int fd, const std::string& line);

// UTF8 与业务字段校验
bool is_valid_utf8(const std::string& text);
bool is_valid_nickname(const std::string& nickname);
bool is_valid_message(const std::string& message);

// 获取服务端本地时间，格式 HH:MM:SS
std::string current_time_hhmmss();

}  // namespace chatroom

#endif
