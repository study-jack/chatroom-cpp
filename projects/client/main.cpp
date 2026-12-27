#include "client/client.hpp"

#include <signal.h>
#include <stdlib.h>

/*
 * 负责人：
 * 功能：
 *   1. 客户端进程入口
 *   2. 创建 Client 对象并调用 run()
 * 参数：
 *   argc 命令行参数数量
 *   argv 命令行参数数组；argv[1] 为主机地址，argv[2] 为端口
 * 返回值：
 *   客户端退出码
 */
int main(int argc, char** argv)
{
    const char* host = "127.0.0.1";
    int port = 8888;

    if (argc > 1) {
        host = argv[1];
    }
    if (argc > 2) {
        char* end = NULL;
        long value = strtol(argv[2], &end, 10);
        port = (*end == '\0' && value >= 1 && value <= 65535)
            ? static_cast<int>(value) : 0;
    }

    // 对端断开时让写入返回错误，由客户端清理连接
    signal(SIGPIPE, SIG_IGN);
    chatroom::Client client(host, port);
    return client.run();
}
