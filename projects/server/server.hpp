#ifndef CHATROOM_SERVER_SERVER_HPP
#define CHATROOM_SERVER_SERVER_HPP

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <map>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>

#include "server/account/accountService.hpp"
#include "server/onlineregistry/onlineRegistry.hpp"
#include "server/session/session.hpp"
#include "server/threadpool/threadPool.hpp"
#include "server/view/view.hpp"
#include "common/message.hpp"
#include "server/epoll/epoll.hpp"

namespace chatroom {

// V1.0 服务端
// 线程模型：主线程 accept，连接任务交给 pthread 线程池
// 所有 *_locked 函数要求调用者已经持有 state_mutex_



class Server {
public:
    explicit Server(int port = 8888, size_t worker_count = 32);
    ~Server();

    int run();
    void stop();
    void set_account_service(AccountService* account_service);
    //设置静态桥接函数，用于使用线程池时，将对象的serve_client函数能够传入线程池中
    // static void serve_client_task(void* argument);

private:
    Server(const Server&);
    Server& operator=(const Server&);

    bool start_listening(std::string& error);
    // void accept_loop();
    // void serve_client(Session* session);

    void handle_request_locked(Session* session, const Request& request);
    void handle_login_locked(Session* session, const Request& request);
    void handle_register_locked(Session* session, const Request& request);
    void handle_account_login_locked(Session* session, const Request& request);
    void handle_public_chat_locked(Session* session, const std::string& text);
    void handle_private_chat_locked(Session* session,
                                    const std::string& target,
                                    const std::string& text);
    void handle_users_locked(Session* session);
    void handle_disconnect_locked(Session* session);

    void send_event_locked(Session* session, const Event& event);
    void send_error_locked(Session* session,
                           const std::string& code,
                           const std::string& text);
    void broadcast_event_locked(const Event& event, Session* exclude = NULL);
    void notify_join_locked(Session* joined);
    void notify_leave_locked(Session* left, const std::string& nickname);

    //接入epoll后修改或增加接口
    static void session_task(void* argument);
    void accept_clients();
    bool read_client(Session* session);
    void handle_io(Session* session, uint32_t events);
    void close_session(Session* session);
    void enqueue_request(Session* session, const std::string& line);
    void process_session(uint64_t id);
    void cleanup_sessions();
    
    std::vector<std::string> online_nicknames_locked() const;
    Event make_system_event_locked(const std::string& text) const;

    int port_;
    int listen_fd_;
    uint64_t next_message_id_;
    volatile bool running_;

    pthread_mutex_t state_mutex_;
    OnlineRegistry online_;
    threadPool thread_pool_;
    ServerView view_;

    //epoll用字段
    uint64_t next_id_;
    std::map<uint64_t, Session*> sessions_;
    Epoll epoll_;

    //为了在服务端关闭时断开所有客户端连接(包括tcp连接成功但未登录，被read_line阻塞的客户端)，引入活跃用户表
    // std::map<int,Session*>active_sessions_;

    // V1.0 使用 SQLite 账号服务；由 main 注入
    AccountService* account_service_;
};

//用于将对象和会话的信息打包发给线程池
// struct ClientTask{
//     Server* server;
//     Session* session;
// };

//用于将请求信息打包给线程池
struct SessionTask
{
    Server* server;
    uint64_t id;
};


}  // namespace chatroom

#endif
