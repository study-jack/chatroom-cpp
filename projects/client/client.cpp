#include "client/client.hpp"

#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <sstream>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

namespace chatroom {

/*
 * 负责人：干
 * 功能：
 *   1. 保存服务端地址和端口
 * 参数：
 *   host 服务端主机地址，默认 127.0.0.1
 *   port 服务端端口，默认 8888
 * 返回值：
 *   无
 */
Client::Client(std::string host, int port)
    : host_(host),
      port_(port),
      fd_(-1),
      running_(false),
      failed_(false),
      logged_in_(false)
{
    mutex_ready_ = pthread_mutex_init(&output_mutex_, NULL) == 0;
}

/*
 * 负责人：干
 * 功能：
 *   1. 释放客户端占用的资源
 * 参数：
 *   无
 * 返回值：
 *   无
 */
Client::~Client()
{
    if (mutex_ready_) {
        pthread_mutex_destroy(&output_mutex_);
    }
}

/*
 * 负责人：干
 * 功能：
 *   1. 连接服务端并进入交互循环
 * 参数：
 *   无
 * 返回值：
 *   连接失败返回非 0；正常结束返回 0
 */
int Client::run()
{
    if (!mutex_ready_) {
        view_.show_error("无法初始化互斥锁");
        return 1;
    }

    std::string error;
    if (!connect_to_server(error)) {
        view_.show_connection_failed(host_, port_, error);
        return 1;
    }

    pthread_mutex_lock(&output_mutex_);
    running_ = true;
    failed_ = false;
    logged_in_ = false;
    view_.show_connected(host_, port_);
    view_.show_login_required();
    view_.show_prompt(false);
    pthread_mutex_unlock(&output_mutex_);

    // 把当前对象传给接收线程，主线程继续处理键盘输入
    int result = pthread_create(&receiver_thread_, NULL, receiver_entry, this);
    if (result != 0) {
        disconnect_and_exit(strerror(result));
    } else {
        input_loop();
        // 先停止收发，唤醒等待读取的线程，再等待它退出
        stop();
        pthread_join(receiver_thread_, NULL);
    }

    // 两个线程都不再使用连接后，由主线程统一关闭
    close(fd_);
    fd_ = -1;
    view_.show_exit();
    return failed_ ? 1 : 0;
}

/*
 * 负责人：干
 * 功能：
 *   1. 请求客户端停止运行
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::stop()
{
    if (!mutex_ready_) {
        return;
    }
    pthread_mutex_lock(&output_mutex_);
    if (running_) {
        running_ = false;
        shutdown(fd_, SHUT_RDWR);
    }
    pthread_mutex_unlock(&output_mutex_);
}

/*
 * 负责人：干
 * 功能：
 *   1. 建立 TCP 连接
 * 参数：
 *   error 失败时写入错误原因
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Client::connect_to_server(std::string& error)
{
    if (port_ < 1 || port_ > 65535 || host_.empty()) {
        error = "地址或端口无效";
        return false;
    }

    std::ostringstream service;
    service << port_;
    struct addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* addresses = NULL;
    int result = getaddrinfo(host_.c_str(), service.str().c_str(), &hints, &addresses);
    if (result != 0) {
        error = gai_strerror(result);
        return false;
    }

    // 同一主机名可能对应多个地址，依次尝试直到连接成功
    for (struct addrinfo* addr = addresses; addr; addr = addr->ai_next) {
        fd_ = socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
        if (fd_ < 0) {
            error = strerror(errno);
            continue;
        }
        if (connect(fd_, addr->ai_addr, addr->ai_addrlen) == 0) {
            break;
        }
        error = strerror(errno);
        close(fd_);
        fd_ = -1;
    }
    freeaddrinfo(addresses);
    return fd_ >= 0;
}

/*
 * 负责人：干
 * 功能：
 *   1. 主线程输入循环
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::input_loop()
{
    // 定期检查停止标志，避免服务端断开后仍在等待用户按回车
    struct pollfd input = { STDIN_FILENO, POLLIN, 0 };
    std::string line;
    bool too_long = false;
    while (is_running()) {
        int ready = poll(&input, 1, 100);
        if (ready == 0 || (ready < 0 && errno == EINTR)) {
            continue;
        }
        if (ready < 0 || (input.revents & (POLLERR | POLLNVAL))) {
            disconnect_and_exit("终端输入失败");
            return;
        }

        char buffer[1024];
        ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            disconnect_and_exit("终端输入失败");
            return;
        }
        if (count == 0) {
            if (!line.empty() || too_long) {
                process_input(line, too_long);
            }
            return;
        }
        for (ssize_t i = 0; i < count; ++i) {
            if (buffer[i] == '\n') {
                if (!process_input(line, too_long)) {
                    return;
                }
                line.clear();
                too_long = false;
            } else if (line.size() <= kMaxLineBytes) {
                line += buffer[i];
            } else {
                too_long = true;
            }
        }
    }
}

/*
 * 负责人：干
 * 功能：
 *   1. 接收线程循环，读取并处理服务端事件
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Client::receive_loop()
{
    while (is_running()) {
        std::string line;
        LineReadResult result = read_line(fd_, line);
        if (result == LINE_CLOSED || result == LINE_ERROR) {
            disconnect_and_exit("");
            return;
        }
        Event event = Event();
        if (result == LINE_OK && parse_server_event(line, event)) {
            handle_event(event);
        } else {
            pthread_mutex_lock(&output_mutex_);
            if (running_) {
                view_.show_protocol_error();
                view_.show_prompt(logged_in_);
            }
            pthread_mutex_unlock(&output_mutex_);
        }
    }
}

/*
 * 负责人：干
 * 功能：
 *   1. 处理一条服务端事件
 * 参数：
 *   event 解析后的服务端事件
 * 返回值：
 *   无
 */
void Client::handle_event(const Event& event)
{
    pthread_mutex_lock(&output_mutex_);
    if (!running_) {
        pthread_mutex_unlock(&output_mutex_);
        return;
    }
    switch (event.type) {
    case EVENT_LOGIN_OK:
        logged_in_ = true;
        view_.show_login_success(event.nickname);
        break;
    case EVENT_REGISTER_OK:
        view_.show_register_success();
        break;
    case EVENT_CHAT:
        view_.show_chat(event);
        break;
    case EVENT_PRIVATE:
        view_.show_private(event);
        break;
    case EVENT_USER_LIST:
        view_.show_users(event);
        break;
    case EVENT_SYSTEM:
        view_.show_system(event);
        break;
    case EVENT_ERROR:
        if (event.code == error_code::kNotLoggedIn) {
            logged_in_ = false;
        }
        view_.show_error(event.text.empty() ? event.code : event.text);
        break;
    default:
        view_.show_protocol_error();
        break;
    }
    view_.show_prompt(logged_in_);
    pthread_mutex_unlock(&output_mutex_);
}

/*
 * 负责人：干
 * 功能：
 *   1. 向服务端发送一行用户输入
 * 参数：
 *   line 要发送的用户输入
 * 返回值：
 *   发送成功返回 true，失败返回 false
 */
bool Client::send_user_line(const std::string& line)
{
    if (!write_line(fd_, line)) {
        disconnect_and_exit("发送失败");
        return false;
    }
    return true;
}

/*
 * 负责人：干
 * 功能：
 *   1. 输出断开提示并结束客户端
 * 参数：
 *   message 断开原因
 * 返回值：
 *   无
 */
void Client::disconnect_and_exit(const std::string& message)
{
    pthread_mutex_lock(&output_mutex_);
    if (running_) {
        running_ = false;
        failed_ = true;
        shutdown(fd_, SHUT_RDWR);
        if (message.empty()) {
            view_.show_connection_lost();
        } else {
            view_.show_error(message);
        }
    }
    pthread_mutex_unlock(&output_mutex_);
}

/*
 * 负责人：干
 * 功能：接收线程从参数中取回客户端对象，进入接收循环
 * 参数：argument 指向创建线程时传入的 Client 对象
 * 返回值：线程结束时返回 NULL
 */
void* Client::receiver_entry(void* argument)
{
    static_cast<Client*>(argument)->receive_loop();
    return NULL;
}

/*
 * 负责人：干
 * 功能：在互斥锁保护下读取两个线程共享的运行状态
 * 参数：无
 * 返回值：客户端仍在运行时返回 true
 */
bool Client::is_running()
{
    pthread_mutex_lock(&output_mutex_);
    bool running = running_;
    pthread_mutex_unlock(&output_mutex_);
    return running;
}

/*
 * 负责人：干
 * 功能：检查一行输入，在本地处理 /help 和 /quit，其余命令交给服务端
 * 参数：line 为输入内容，函数会移除末尾的回车符
 *       too_long 表示读取时已丢弃超长部分
 * 返回值：继续读取返回 true，结束输入循环返回 false
 */
bool Client::process_input(std::string& line, bool too_long)
{
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    if (!is_running() || (!too_long && line == "/quit")) {
        return false;
    }

    pthread_mutex_lock(&output_mutex_);
    if (too_long || line.size() > kMaxLineBytes) {
        view_.show_error("输入行过长");
    } else if (line.find('\r') != std::string::npos ||
               line.find('\0') != std::string::npos) {
        view_.show_error("输入包含非法字符");
    } else if (line == "/help") {
        view_.show_help();
    } else if (!line.empty()) {
        // 发送可能阻塞，先释放锁，让接收线程仍能显示消息
        pthread_mutex_unlock(&output_mutex_);
        if (!send_user_line(line)) {
            return false;
        }
        pthread_mutex_lock(&output_mutex_);
    }
    if (running_) {
        view_.show_prompt(logged_in_);
    }
    pthread_mutex_unlock(&output_mutex_);
    return true;
}

}  // namespace chatroom
