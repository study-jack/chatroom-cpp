#include "common/message.hpp"
#include <sys/socket.h>
#include <errno.h>
namespace chatroom {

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
    // TODO: 解析客户端请求
    return false;
}

/*
 * 负责人：隔岸观你
 * 功能：
 *   1. 将服务端事件编码成一行文本
 * 参数：
 *   event 要编码的服务端事件
 * 返回值：
 *   不含换行符的事件文本
 */
std::string encode_event(const Event& event)
{
    // TODO: 编码服务端事件
    return std::string();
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
    // TODO: 解析服务端事件
    return false;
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
 *   HH:MM:SS 格式的时间字符串
 */
std::string current_time_hhmmss()
{
    // TODO: 生成 HH:MM:SS 时间
    return std::string();
}

}  // namespace chatroom
