#include "server/account/sqliteAccountService.hpp"
#include "server/server.hpp"

#include <stdlib.h>

/*
 * 负责人：
 * 功能：
 *   1. 服务端进程入口
 *   2. 创建 SQLite 账号服务和 Server 对象
 * 参数：
 *   argc 命令行参数数量
 *   argv 命令行参数数组；argv[1] 为端口，argv[2] 为数据库路径
 * 返回值：
 *   服务端退出码
 */
int main(int argc, char** argv)
{
    int port = 8888;
    const char* db_path = "chatroom.db";

    if (argc > 1) {
        port = atoi(argv[1]);
    }
    if (argc > 2) {
        db_path = argv[2];
    }

    chatroom::SqliteAccountService account_service(db_path);
    chatroom::Server server(port);
    server.set_account_service(&account_service);

    return server.run();
}
