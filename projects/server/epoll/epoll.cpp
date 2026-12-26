#include "server/epoll/epoll.hpp"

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
    : epoll_fd_(-1)
{
    // TODO: 初始化 epoll 对象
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
    // TODO: 关闭 epoll 文件描述符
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
    // TODO: 调用 epoll_create/epoll_create1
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
    // TODO: 调用 epoll_ctl(EPOLL_CTL_ADD)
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
    // TODO: 调用 epoll_ctl(EPOLL_CTL_MOD)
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
    // TODO: 调用 epoll_ctl(EPOLL_CTL_DEL)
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
    // TODO: 调用 epoll_wait
    return -1;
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
    // TODO: close epoll_fd_
}

}  // namespace chatroom
