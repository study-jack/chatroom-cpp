#include "common/message.hpp"

#include <errno.h>
#include <limits>
#include <locale>
#include <sstream>
#include <sys/socket.h>
#include <time.h>

namespace chatroom {
namespace {

// read_line 已移除行尾。保留水平制表符，拒绝换行、NUL 和终端控制符。
bool has_control_char(const std::string& line)
{
    for (size_t i = 0; i < line.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(line[i]);
        if ((c < 0x20 && c != '\t') || c == 0x7F) {
            return true;
        }
        // UTF-8 中的 U+0080 至 U+009F
        if (c == 0xC2 && i + 1 < line.size() &&
            static_cast<unsigned char>(line[i + 1]) <= 0x9F) {
            return true;
        }
    }
    return false;
}

bool reject_request(std::string& error, const char* code)
{
    error = code;
    return false;
}

// 客户端指令按空白拆分参数，聊天正文保留中间与末尾的空格。
bool read_request(const std::string& line, Request& req, std::string& error)
{
    if (line.size() > kMaxLineBytes) {
        return reject_request(error, error_code::kLineTooLong);
    }
    if (!is_valid_utf8(line)) {
        return reject_request(error, error_code::kInvalidUtf8);
    }
    if (has_control_char(line)) {
        return reject_request(error, error_code::kBadParams);
    }

    if (line.empty() || line[0] != '/') {
        req.type = REQUEST_PUBLIC_CHAT;
        req.text = line;
    } else {
        std::istringstream in(line);
        in.imbue(std::locale::classic());
        std::string command, extra;
        in >> command;

        if (command == "/users") {
            if (in >> extra) {
                return reject_request(error, error_code::kBadParams);
            }
            req.type = REQUEST_USERS;
            return true;
        }

        if (command == "/login" || command == "/register") {
            std::string name;
            if (!(in >> name)) {
                return reject_request(error, error_code::kBadParams);
            }
            if (!(in >> req.password)) {
                if (command == "/register") {
                    return reject_request(error, error_code::kBadParams);
                }
                if (!is_valid_nickname(name)) {
                    return reject_request(error, error_code::kNicknameInvalid);
                }
                req.type = REQUEST_LOGIN;
                req.nickname = name;
                return true;
            }
            if (in >> extra) {
                return reject_request(error, error_code::kBadParams);
            }
            // 账号登录成功后，用户名也要能用作在线昵称。
            if (!is_valid_nickname(name)) {
                return reject_request(error, error_code::kAccountInvalidInput);
            }
            req.type = command == "/login" ? REQUEST_ACCOUNT_LOGIN : REQUEST_REGISTER;
            req.username = name;
            return true;
        }

        if (command == "/msg") {
            if (!(in >> req.target)) {
                return reject_request(error, error_code::kBadParams);
            }
            if (!is_valid_nickname(req.target)) {
                return reject_request(error, error_code::kNicknameInvalid);
            }
            req.type = REQUEST_MSG;
        } else if (command == "/say") {
            req.type = REQUEST_SAY;
        } else {
            // /help 与 /quit 由客户端本地处理。
            return reject_request(error, error_code::kUnknownCommand);
        }

        if (in.eof()) {
            return reject_request(error, error_code::kBadParams);
        }
        std::getline(in >> std::ws, req.text);
    }

    if (req.text.size() > kMaxMessageBytes) {
        return reject_request(error, error_code::kMessageTooLong);
    }
    if (!is_valid_message(req.text)) {
        return reject_request(error, error_code::kMessageEmpty);
    }
    return true;
}

bool valid_timestamp(const std::string& value)
{
    if (value.size() != 8 || value[2] != ':' || value[5] != ':') {
        return false;
    }
    for (size_t i = 0; i < value.size(); ++i) {
        if (i != 2 && i != 5 && (value[i] < '0' || value[i] > '9')) {
            return false;
        }
    }
    return value.compare(0, 2, "23") <= 0 && value[3] <= '5' && value[6] <= '5';
}

// 仅接受十进制无符号 ID，在乘以 10 前检查是否越界。
bool parse_id(const std::string& token, uint64_t& id)
{
    if (token.empty()) {
        return false;
    }
    id = 0;
    for (size_t i = 0; i < token.size(); ++i) {
        if (token[i] < '0' || token[i] > '9') {
            return false;
        }
        const unsigned digit = token[i] - '0';
        if (id > (std::numeric_limits<uint64_t>::max() - digit) / 10) {
            return false;
        }
        id = id * 10 + digit;
    }
    return true;
}

bool valid_event(const Event& e)
{
    switch (e.type) {
    case EVENT_LOGIN_OK:
        return is_valid_nickname(e.nickname);
    case EVENT_REGISTER_OK:
        return true;
    case EVENT_CHAT:
    case EVENT_PRIVATE:
        return valid_timestamp(e.timestamp) && is_valid_nickname(e.from) &&
               (e.type == EVENT_CHAT || is_valid_nickname(e.to)) &&
               is_valid_message(e.text);
    case EVENT_USER_LIST:
        for (size_t i = 0; i < e.users.size(); ++i) {
            if (!is_valid_nickname(e.users[i])) {
                return false;
            }
        }
        return true;
    case EVENT_SYSTEM:
        return valid_timestamp(e.timestamp) && is_valid_message(e.text);
    case EVENT_ERROR:
        return !e.code.empty() &&
               e.code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")
                   == std::string::npos &&
               (e.text.empty() || is_valid_message(e.text));
    default:
        return false;
    }
}

}  // namespace

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 解析一行客户端请求
 *   2. 支持游客昵称登录、账号注册、账号登录、公聊、私聊和在线列表
 * 参数：
 *   line 不含换行符的客户端请求文本
 *   request 解析成功时写入请求内容
 *   error_code 解析失败时写入错误码
 * 返回值：
 *   成功返回 true；失败返回 false
 */
bool parse_client_request(const std::string& line,
                          Request& request,
                          std::string& error_code)
{
    error_code.clear();
    Request result = Request();
    if (!read_request(line, result, error_code)) {
        request = Request();
        return false;
    }
    request = result;
    return true;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 将服务端事件编码成一行文本
 * 参数：
 *   event 要编码的服务端事件
 * 返回值：
 *   不含换行符的事件文本，事件非法或超长时返回空字符串
 */
std::string encode_event(const Event& event)
{
    // 服务端与客户端共享本文件。固定字段以一个空格分隔，正文放在最后。
    if (!valid_event(event)) {
        return std::string();
    }

    std::ostringstream out;
    out.imbue(std::locale::classic());
    switch (event.type) {
    case EVENT_LOGIN_OK:
        out << "LOGIN_OK " << event.nickname;
        break;
    case EVENT_REGISTER_OK:
        out << "REGISTER_OK";
        break;
    case EVENT_CHAT:
    case EVENT_PRIVATE:
        out << (event.type == EVENT_CHAT ? "CHAT " : "PRIVATE ")
            << event.id << ' ' << event.timestamp << ' ' << event.from;
        if (event.type == EVENT_PRIVATE) {
            out << ' ' << event.to;
        }
        out << ' ' << event.text;
        break;
    case EVENT_USER_LIST:
        out << "USER_LIST";
        for (size_t i = 0; i < event.users.size(); ++i) {
            out << ' ' << event.users[i];
            if (out.tellp() > static_cast<std::streamoff>(kMaxLineBytes)) {
                return std::string();
            }
        }
        break;
    case EVENT_SYSTEM:
        out << "SYSTEM " << event.timestamp << ' ' << event.text;
        break;
    case EVENT_ERROR:
        out << "ERROR " << event.code;
        if (!event.text.empty()) {
            out << ' ' << event.text;
        }
        break;
    default:
        return std::string();
    }

    const std::string line = out.str();
    if (!out || line.size() > kMaxLineBytes || has_control_char(line)) {
        return std::string();
    }
    return line;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 解析一行服务端事件，供客户端使用
 * 参数：
 *   line 不含换行符的服务端事件文本
 *   event 解析成功时写入事件内容
 * 返回值：
 *   成功返回 true；格式不合法返回 false
 */
bool parse_server_event(const std::string& line, Event& event)
{
    if (line.empty() || line.size() > kMaxLineBytes ||
        !is_valid_utf8(line) || has_control_char(line)) {
        return false;
    }

    // 仅在整行验证通过后写入调用方的对象。
    Event result = Event();
    std::istringstream in(line);
    std::string kind;
    std::getline(in, kind, ' ');

    if (kind == "LOGIN_OK") {
        result.type = EVENT_LOGIN_OK;
        std::getline(in, result.nickname);
    } else if (kind == "REGISTER_OK" && in.eof()) {
        result.type = EVENT_REGISTER_OK;
    } else if (kind == "CHAT" || kind == "PRIVATE") {
        result.type = kind == "CHAT" ? EVENT_CHAT : EVENT_PRIVATE;
        std::string id;
        if (!std::getline(in, id, ' ') || !parse_id(id, result.id) ||
            !std::getline(in, result.timestamp, ' ') ||
            !std::getline(in, result.from, ' ')) {
            return false;
        }
        if (result.type == EVENT_PRIVATE && !std::getline(in, result.to, ' ')) {
            return false;
        }
        std::getline(in, result.text);
    } else if (kind == "USER_LIST") {
        result.type = EVENT_USER_LIST;
        while (!in.eof()) {
            std::string name;
            if (!std::getline(in, name, ' ') || name.empty()) {
                return false;
            }
            result.users.push_back(name);
        }
    } else if (kind == "SYSTEM") {
        result.type = EVENT_SYSTEM;
        std::getline(in, result.timestamp, ' ');
        std::getline(in, result.text);
    } else if (kind == "ERROR") {
        result.type = EVENT_ERROR;
        std::getline(in, result.code, ' ');
        if (!in.eof() && !std::getline(in, result.text)) {
            return false;
        }
    } else {
        return false;
    }

    if (!valid_event(result)) {
        return false;
    }
    event = result;
    return true;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 从 socket 读取一整行，并去除行尾
 * 参数：
 *   fd 已连接的 socket 描述符
 *   line 成功时写入读取到的行内容
 * 返回值：
 *   读取结果，取值见 LineReadResult
 */
LineReadResult read_line(int fd, std::string& line)
{
    // 清空上一次接收的数据
    line.clear();

    char ch;
    bool too_long = false;

    while (true) {
        // 每次接收一个字节
        ssize_t n = recv(fd, &ch, 1, 0);

        // 对端关闭连接
        if (n == 0) {
            line.clear();
            return LINE_CLOSED;
        }

        // 接收异常
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }

            line.clear();
            return LINE_ERROR;
        }

        // 收到换行符，说明一条消息结束
        if (ch == '\n') {
            // 兼容 Windows 的换行格式
            if (!line.empty() && line[line.size() - 1] == '\r') {
                line.erase(line.size() - 1);
            }

            if (too_long || line.size() > kMaxLineBytes) {
                line.clear();
                return LINE_TOO_LONG;
            }

            return LINE_OK;
        }

        // 保存接收到的字节，额外预留一个回车符的位置
        if (line.size() < kMaxLineBytes + 1) {
            line += ch;
        } else {
            too_long = true;
        }
    }
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 向 socket 写入一行，并追加换行符
 * 参数：
 *   fd 已连接的 socket 描述符
 *   line 要写入的内容
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool write_line(int fd, const std::string& line)
{
    // 检查协议行长度及非法字符
    if (line.size() > kMaxLineBytes ||
        line.find_first_of("\r\n") != std::string::npos ||
        line.find('\0') != std::string::npos) {
        return false;
    }

    // 添加换行符
    std::string data = line + "\n";

    // 记录已经发送的字节数
    size_t sent = 0;

    while (sent < data.size()) {
        ssize_t n = send(fd,
                         data.c_str() + sent,
                         data.size() - sent,
                         MSG_NOSIGNAL);

        // 被系统信号中断，重新发送
        if (n < 0 && errno == EINTR) {
            continue;
        }

        // 发送失败
        if (n <= 0) {
            return false;
        }

        sent += n;
    }

    return true;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查文本是否为合法 UTF8
 * 参数：
 *   text 待检查文本
 * 返回值：
 *   合法返回 true，否则返回 false
 */
// 读取一个已经通过 UTF8 校验的字符
static uint32_t next_codepoint(const std::string& text, size_t& i)
{
    unsigned char c = static_cast<unsigned char>(text[i++]);

    if (c < 0x80) {
        return c;
    }

    uint32_t value;

    if (c < 0xE0) {
        value = c & 0x1F;
    } else if (c < 0xF0) {
        value = c & 0x0F;
    } else {
        value = c & 0x07;
    }

    while (i < text.size()) {
        unsigned char next = static_cast<unsigned char>(text[i]);

        if ((next & 0xC0) != 0x80) {
            break;
        }

        value = (value << 6) | (next & 0x3F);
        ++i;
    }

    return value;
}

// 判断是否为空白字符
static bool is_space_character(uint32_t c)
{
    return (c >= 0x09 && c <= 0x0D) ||
           c == 0x20 ||
           c == 0x85 ||
           c == 0xA0 ||
           c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) ||
           c == 0x2028 ||
           c == 0x2029 ||
           c == 0x202F ||
           c == 0x205F ||
           c == 0x3000;
}
bool is_valid_utf8(const std::string& text)
{
    size_t i = 0;

    while (i < text.size()) {
        // 读取首字节
        unsigned char c = static_cast<unsigned char>(text[i]);

        size_t length = 0;

        // 判断当前字符占用的字节数
        if (c <= 0x7F) {
            length = 1;
        } else if (c >= 0xC2 && c <= 0xDF) {
            length = 2;
        } else if (c >= 0xE0 && c <= 0xEF) {
            length = 3;
        } else if (c >= 0xF0 && c <= 0xF4) {
            length = 4;
        } else {
            return false;
        }

        // 检查剩余字节是否足够
        if (text.size() - i < length) {
            return false;
        }

        // 检查后续字节是否合法
        for (size_t j = 1; j < length; ++j) {
            unsigned char next =
                static_cast<unsigned char>(text[i + j]);

            if (next < 0x80 || next > 0xBF) {
                return false;
            }
        }

        // 检查特殊编码范围
        if (length >= 3) {
            unsigned char second =
                static_cast<unsigned char>(text[i + 1]);

            if (c == 0xE0 && second < 0xA0) {
                return false;
            }

            if (c == 0xED && second > 0x9F) {
                return false;
            }

            if (c == 0xF0 && second < 0x90) {
                return false;
            }

            if (c == 0xF4 && second > 0x8F) {
                return false;
            }
        }

        // 移动到下一个字符
        i += length;
    }

    return true;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查昵称是否符合协议规则
 * 参数：
 *   nickname 待检查昵称
 * 返回值：
 *   合法返回 true，否则返回 false
 */
bool is_valid_nickname(const std::string& nickname)
{
    // 检查昵称长度
    if (nickname.empty() || nickname.size() > kMaxNicknameBytes) {
        return false;
    }

    // 检查 UTF8 编码
    if (!is_valid_utf8(nickname)) {
        return false;
    }

    // 检查空白字符及控制字符
    size_t i = 0;

    while (i < nickname.size()) {
        uint32_t c = next_codepoint(nickname, i);

        if (is_space_character(c) ||
            c < 0x20 ||
            (c >= 0x7F && c <= 0x9F)) {
            return false;
        }
    }
    return true;  
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 检查聊天正文是否符合协议规则
 * 参数：
 *   message 待检查正文
 * 返回值：
 *   合法返回 true，否则返回 false
 */
bool is_valid_message(const std::string& message)
{
   if (message.empty() || message.size() > kMaxMessageBytes) {
        return false;
    }

    // 检查 UTF8 编码
    if (!is_valid_utf8(message)) {
        return false;
    }

    // 判断是否存在有效内容
    bool has_content = false;
    size_t i = 0;

    while (i < message.size()) {
        uint32_t c = next_codepoint(message, i);

        // 禁止行协议中的非法字符
        if (c == '\n' || c == '\r' || c == '\0') {
            return false;
        }

        if (!is_space_character(c)) {
            has_content = true;
        }
    }

    return has_content;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 获取服务端本地时间
 * 参数：
 *   无
 * 返回值：
 *   HH:MM:SS 格式的时间字符串，系统调用失败时返回空字符串
 */
std::string current_time_hhmmss()
{
    const time_t now = time(NULL);
    struct tm local;
    char buffer[9];

    if (now == static_cast<time_t>(-1) || localtime_r(&now, &local) == NULL ||
        strftime(buffer, sizeof(buffer), "%H:%M:%S", &local) != 8) {
        return std::string();
    }
    return buffer;
}

}  // namespace chatroom
