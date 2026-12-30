#include "server/epoll/epoll.hpp"

#include <sys/epoll.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <vector>

namespace chatroom {

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 构造 epoll 接口对象
 * 参数：
 *   无
 * 返回值：
 *   无
 */
Epoll::Epoll()
{
    epoll_fd_ = -1;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 释放 epoll 对象
 * 参数：
 *   无
 * 返回值：
 *   无
 */
Epoll::~Epoll()
{
    if (epoll_fd_ >= 0) {
        close();
    }
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 创建 epoll 文件描述符
 * 参数：
 *   无
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Epoll::create()
{
    if (epoll_fd_ >= 0) {
        close();
    }

    epoll_fd_ = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd_ >= 0) {
        return true;
    }
    return false;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 添加被监听的 fd
 * 参数：
 *   fd 要监听的描述符
 *   events 事件掩码
 *   data 事件附加数据
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Epoll::add(int fd, unsigned int events, void* data)
{
    struct epoll_event ev;
    memset(&ev,0,sizeof(ev));
    ev.events = events;
    ev.data.ptr =data;
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) == 0) {
        return true;
    }
    return false;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 修改已监听的 fd
 * 参数：
 *   fd 要修改的描述符
 *   events 事件掩码
 *   data 事件附加数据
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Epoll::modify(int fd, unsigned int events, void* data)
{
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.ptr = data;
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) == 0) {
        return true;
    }
    return false;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 移除已监听的 fd
 * 参数：
 *   fd 要移除的描述符
 * 返回值：
 *   成功返回 true，失败返回 false
 */
bool Epoll::remove(int fd)
{
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, NULL) == 0) {
        return true;
    }
    return false;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 等待 epoll 事件
 * 参数：
 *   events 输出事件数组
 *   max_events 输出数组容量
 *   timeout_ms 等待毫秒数
 * 返回值：
 *   就绪事件数量；失败返回负数
 */
int Epoll::wait(EpollEvent* events, int max_events, int timeout_ms)
{
    if (epoll_fd_ < 0 || events == NULL || max_events <= 0) {
        errno = EINVAL;
        return -1;
    }

    std::vector<struct epoll_event> raw(static_cast<size_t>(max_events));
    int num = epoll_wait(epoll_fd_, &raw[0], max_events, timeout_ms);
    if (num < 0) {
        return -1;
    }

    for (int i = 0; i < num; ++i) {
        events[i].events =raw[i].events;
        events[i].data = raw[i].data.ptr;
    }
    return num;
}

/*
 * 负责人：红尘不然
 * 功能：
 *   1. 关闭 epoll 文件描述符
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void Epoll::close()
{
    if (epoll_fd_ >= 0) {
        ::close(epoll_fd_);
        epoll_fd_ = -1;
    }
}

}  // namespace chatroom

