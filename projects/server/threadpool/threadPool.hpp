#ifndef CHATROOM_SERVER_THREAD_POOL_THREAD_POOL_HPP
#define CHATROOM_SERVER_THREAD_POOL_THREAD_POOL_HPP

#include <pthread.h>
#include <stddef.h>
#include <queue>
#include <vector>

namespace chatroom {

// 任务回调类型
typedef void (*TaskFunction)(void* argument);

// 一个待执行任务
struct Task {
    TaskFunction function;
    void* argument;
};

// 固定数量的 pthread 工作线程池
class threadPool {
private:
    std::vector<pthread_t> workers;
    std::queue<Task> tasks;
    pthread_mutex_t task_mutex;
    pthread_cond_t task_condition;
    bool stop;

    void startThreadPool(size_t num_threads);
    static void* workerEntry(void* argument);

    threadPool(const threadPool&);
    threadPool& operator=(const threadPool&);

public:
    explicit threadPool(int threadPoolSize);
    ~threadPool();

    // 停止线程池，处理完队列剩余任务并回收所有工作线程
    void shutdown();

    // 添加一个任务；任务由 function(argument) 执行
    void addTask(TaskFunction function, void* argument);
};

}  // namespace chatroom

#endif
