#include "server/threadpool/threadPool.hpp"

namespace chatroom {

/*
 * 负责人：段
 * 功能：
 *   1. 创建 pthread 工作线程
 * 参数：
 *   num_threads 要创建的线程数量
 * 返回值：
 *   无
 */
void threadPool::startThreadPool(size_t num_threads)
{
    // TODO: 使用 pthread_create 创建工作线程
}

/*
 * 负责人：段
 * 功能：
 *   1. 工作线程入口
 * 参数：
 *   argument 指向线程池对象的指针
 * 返回值：
 *   线程退出时返回 NULL
 */
void* threadPool::workerEntry(void* argument)
{
    // TODO: 等待并执行任务
    return NULL;
}

/*
 * 负责人：段
 * 功能：
 *   1. 初始化线程池并启动工作线程
 * 参数：
 *   threadPoolSize 线程数量
 * 返回值：
 *   无
 */
threadPool::threadPool(int threadPoolSize)
    : stop(false)
{
    // TODO: 初始化 pthread 锁和条件变量，并启动线程池
}

/*
 * 负责人：段
 * 功能：
 *   1. 停止并回收工作线程
 * 参数：
 *   无
 * 返回值：
 *   无
 */
threadPool::~threadPool()
{
    // TODO: 停止线程池并销毁 pthread 锁和条件变量
}

/*
 * 负责人：段
 * 功能：
 *   1. 向任务队列添加任务并唤醒工作线程
 * 参数：
 *   function 任务回调函数
 *   argument 传给回调函数的参数
 * 返回值：
 *   无
 */
void threadPool::addTask(TaskFunction function, void* argument)
{
    // TODO: 将任务加入队列并通知工作线程
}

}  // namespace chatroom
