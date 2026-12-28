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
    for (size_t i = 0; i < num_threads; ++i) {
        pthread_t thread;
        if (pthread_create(&thread, NULL, workerEntry, this) == 0) {
            workers.push_back(thread);
        }
    }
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
    threadPool* pool = static_cast<threadPool*>(argument);
    for (;;) {
        pthread_mutex_lock(&pool->task_mutex);
        while (pool->tasks.empty() && !pool->stop) {
            pthread_cond_wait(&pool->task_condition, &pool->task_mutex);
        }
        if (pool->stop && pool->tasks.empty()) {
            pthread_mutex_unlock(&pool->task_mutex);
            break;
        }
        Task task = pool->tasks.front();
        pool->tasks.pop();
        pthread_mutex_unlock(&pool->task_mutex);
        task.function(task.argument);
    }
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
    if (threadPoolSize <= 0) {
        threadPoolSize = 1;  // 至少创建一个线程
    }
    pthread_mutex_init(&task_mutex, NULL);
    pthread_cond_init(&task_condition, NULL);
    startThreadPool(threadPoolSize);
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
    shutdown();
    pthread_mutex_destroy(&task_mutex);
    pthread_cond_destroy(&task_condition);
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
    if (function == NULL) {
        return;  // 如果回调函数为空，则不添加任务
    }
    pthread_mutex_lock(&task_mutex);
    if (!stop) {
        Task task;
        task.function = function;
        task.argument = argument;
        tasks.push(task);
        pthread_cond_signal(&task_condition);
    }
    pthread_mutex_unlock(&task_mutex);
}

/*
 * 负责人：段
 * 功能：
 *   1. 停止线程池，处理完队列剩余任务并回收所有工作线程
 * 参数：
 *   无
 * 返回值：
 *   无
 */
void threadPool::shutdown()
{
    pthread_mutex_lock(&task_mutex);
    stop = true;
    pthread_cond_broadcast(&task_condition);
    pthread_mutex_unlock(&task_mutex);

    for (size_t i = 0; i < workers.size(); ++i) {
        pthread_join(workers[i], NULL);
    }
    workers.clear();
}

}  // namespace chatroom
