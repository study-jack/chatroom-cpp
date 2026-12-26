#ifndef CHATROOM_SERVER_EPOLL_EPOLL_HPP
#define CHATROOM_SERVER_EPOLL_EPOLL_HPP

namespace chatroom {

// 预留的 epoll 事件结构；后续 Linux 实现使用 epoll_event 映射
struct EpollEvent {
    int fd;
    unsigned int events;
    void* data;
};

// 预留的 epoll 接口；V1.0 暂不接入服务端事件循环
class Epoll {
public:
    Epoll();
    ~Epoll();

    // 创建 epoll 文件描述符
    bool create();

    // 增加、修改、移除被监听的 fd
    bool add(int fd, unsigned int events, void* data);
    bool modify(int fd, unsigned int events, void* data);
    bool remove(int fd);

    // 等待事件；返回事件数量，失败返回负数
    int wait(EpollEvent* events, int max_events, int timeout_ms);

    // 关闭 epoll 文件描述符
    void close();

private:
    Epoll(const Epoll&);
    Epoll& operator=(const Epoll&);

    int epoll_fd_;
};

}  // namespace chatroom

#endif
