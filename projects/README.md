# Chatroom V1.0

## 0 快速配置（新虚拟机从这里开始）

### 0.1 虚拟机需要准备什么

需要一台 Linux 虚拟机，推荐：

- Anolis OS 8 / CentOS / RHEL
- 或 Ubuntu 20.04 及以上、Debian 等常见 Linux 发行版
- CMake 3.16 及以上
- 支持 C++98 的 g++
- pthread 线程库
- SQLite3 开发库
- make
- git，可选，用于拉取代码和上传仓库

本项目使用了 POSIX `pthread`。Windows 上的 Visual Studio/MSVC 没有 Linux 风格的 `pthread.h`，因此不要直接用 Windows 的 Visual Studio 编译。请在 Linux 虚拟机中编译，或者使用 WSL。

### 0.2 获取项目

如果项目已经上传到远程仓库：

```bash
git clone <远程仓库地址>
cd <项目目录>
```

如果没有远程仓库，可以直接上传源码文件夹，或者在虚拟机中解压项目压缩包。

不要把以下目录提交到仓库：

```text
.vs/
out/
build/
*.exe
*.obj
*.o
*.db
```

项目已经提供 `.gitignore`，会自动排除这些生成文件和运行数据。

### 0.3 一键安装依赖

进入项目根目录后执行：

```bash
bash scripts/setup.sh
```

脚本会自动识别 `dnf`、`yum` 或 `apt-get`，并安装编译所需的软件。

### 0.4 手动安装依赖

Anolis OS / CentOS / RHEL：

```bash
sudo dnf install -y gcc-c++ cmake make glibc-devel sqlite-devel git
```

如果系统只提供 yum：

```bash
sudo yum install -y gcc-c++ cmake make glibc-devel sqlite-devel git
```

Ubuntu / Debian：

```bash
sudo apt-get update
sudo apt-get install -y g++ cmake make libc6-dev libsqlite3-dev git
```

### 0.5 pthread 线程库怎么处理

pthread 是 Linux 系统线程库，通常由 glibc 提供。不需要单独安装名为 `thread` 或 `pthread` 的软件包。

需要确认：

- RHEL 系：安装 `glibc-devel`
- Debian 系：安装 `libc6-dev` 或 `build-essential`

验证头文件：

```bash
ls /usr/include/pthread.h
```

项目 CMake 已经写了：

```cmake
find_package(Threads REQUIRED)
target_link_libraries(chatroom_server PRIVATE Threads::Threads)
```

CMake 会自动添加 `-pthread` 编译和链接选项。

如果手动编译，不要忘记：

```bash
g++ -std=c++98 ... -pthread ... -lsqlite3
```

如果链接时报：

```text
undefined reference to pthread_create
```

说明编译命令缺少 `-pthread`；使用本项目的 CMake 构建时已经自动处理。

### 0.6 SQLite 需要做什么

SQLite 是嵌入式数据库，不需要安装或启动 SQLite 服务端。

只需要安装开发库：

- Anolis / CentOS / RHEL：`sqlite-devel`
- Ubuntu / Debian：`libsqlite3-dev`

验证头文件：

```bash
ls /usr/include/sqlite3.h
```

编译时 CMake 会自动查找 SQLite3：

```cmake
find_package(SQLite3 REQUIRED)
```

如果提示找不到 SQLite3，请先安装对应的开发包。仍无法找到时，可以手动指定：

```bash
cmake -S . -B build \
    -DSQLite3_INCLUDE_DIR=/usr/include \
    -DSQLite3_LIBRARY=/usr/lib64/libsqlite3.so
```

### 0.7 编译

在项目根目录执行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

生成文件在：

```text
build/chatroom_server
build/chatroom_client
```

如果使用 Release 构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### 0.8 运行

服务端：

```bash
./build/chatroom_server 8888 chatroom.db
```

参数：

```text
chatroom_server [端口] [SQLite数据库路径]
```

客户端：

```bash
./build/chatroom_client 127.0.0.1 8888
```

参数：

```text
chatroom_client [服务端地址] [端口]
```

当前状态提醒：

- `main()` 已经实现
- `Server::run()` 和 `Client::run()` 仍然是空壳
- 因此当前程序运行后会直接返回，不会真正监听端口或连接服务端
- SQLite 账号服务已经接入构建和 main，但数据库读写仍是 TODO

如果以后服务端实现完成，并需要从宿主机或其他机器连接虚拟机中的服务端，需要在虚拟机防火墙或云安全组中放行对应端口，例如 TCP 8888。

### 0.9 上传到远程仓库

这个项目目录已经清理掉 `.vs` 和 `out`，并提供了 `.gitignore`。可以直接初始化并上传：

```bash
git init
git add .
git commit -m "Initial commit"
git branch -M main
git remote add origin <远程仓库地址>
git push -u origin main
```

如果仓库已经存在，跳过 `git init` 和 `git remote add`，直接提交并推送即可。

上传前可以检查：

```bash
git status
```

确认没有 `.vs/`、`out/`、`build/`、`.db` 等生成文件进入提交。

### 0.10 常见问题

#### 找不到 pthread.h

安装 `glibc-devel` 或 `libc6-dev`。

#### 找不到 sqlite3.h

安装 `sqlite-devel` 或 `libsqlite3-dev`。

#### CMake 提示 SQLite3 not found

先确认 `sqlite3.h` 和 `libsqlite3.so` 已经安装。也可以执行：

```bash
find /usr -name "sqlite3.h"
find /usr -name "libsqlite3.so*"
```

再把找到的路径传给 CMake。

#### 在 Windows Visual Studio 中编译失败

本项目使用 `pthread`，当前设计面向 Linux 虚拟机，不要在 Windows MSVC 中直接编译。请改用 Linux 虚拟机或 WSL。

#### pthread 编译警告

当前代码是接口骨架，很多参数暂时没有使用。开启 `-Wextra` 时可能出现未使用参数警告，这是空壳阶段的正常现象。

## 1 项目范围

V1.0 包含：

- 游客昵称登录
- SQLite 账号注册和账号登录
- 单大厅公共聊天
- 私聊
- 在线用户列表
- 用户加入/离开通知
- 错误事件

不包含：

- 多房间
- 心跳
- 历史记录
- 配置文件
- 日志系统
- JSON 协议
- 表情处理

## 2 当前状态

- 服务端和客户端 `main()` 已实现。
- `main()` 负责创建对象、解析简单命令行参数并注入 SQLite 账号服务。
- 各模块的类和函数接口已经定义。
- 除 `main()`、构造函数、简单 setter 和默认返回值外，聊天业务函数仍然为空壳。
- 服务端当前没有真正监听端口。
- 客户端当前没有真正连接服务端。
- CMake 已经链接 pthread 和 SQLite，项目可以构建。
- `Epoll` 只是预留接口，当前服务端使用 pthread 线程池阻塞读取，不接入 epoll。

## 3 代码风格

本项目固定使用：

```text
C++98 + pthread + 基础 STL
```

约定：

- 使用 `class`、`struct`、原始指针和传统构造函数。
- 使用 `std::string`、`std::vector`、`std::map`、`std::queue`。
- 线程使用 `pthread_t`、`pthread_mutex_t`、`pthread_cond_t`。
- 不使用 `auto`、lambda、range-for、`nullptr`。
- 不使用 `enum class`、`std::optional`、`std::string_view`、`std::function`。
- 不使用 `std::thread`、`std::mutex`、`std::condition_variable`、`std::atomic`。
- 不使用智能指针、`= delete`、`= default`、`override`、`constexpr` 等 C++11 及以后特性。

## 4 目录结构

```text
projects/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── .gitattributes
├── .editorconfig
├── scripts/
│   └── setup.sh
├── common/
│   ├── CMakeLists.txt
│   ├── message.hpp
│   └── message.cpp
├── server/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── server.hpp
│   ├── server.cpp
│   ├── account/
│   │   ├── accountService.hpp
│   │   ├── accountService.cpp
│   │   ├── sqliteAccountService.hpp
│   │   └── sqliteAccountService.cpp
│   ├── epoll/
│   │   ├── epoll.hpp
│   │   └── epoll.cpp
│   ├── session/
│   │   ├── session.hpp
│   │   └── session.cpp
│   ├── onlineregistry/
│   │   ├── onlineRegistry.hpp
│   │   └── onlineRegistry.cpp
│   ├── threadpool/
│   │   ├── threadPool.hpp
│   │   └── threadPool.cpp
│   └── view/
│       ├── view.hpp
│       └── view.cpp
└── client/
    ├── CMakeLists.txt
    ├── main.cpp
    ├── client.hpp
    ├── client.cpp
    └── view/
        ├── view.hpp
        └── view.cpp
```

## 5 模块职责

### common

`common/message.hpp` 定义双方共用的协议类型：

- `Request`：客户端请求
- `Event`：服务端事件
- `RequestType`：游客登录、账号登录、账号注册、公聊、私聊、在线列表
- `EventType`：登录成功、注册成功、公共聊天、私聊、在线列表、系统通知、错误
- `LineReadResult`：按行读取结果
- 错误码和 UTF8、昵称、消息校验函数

`common/message.cpp` 负责协议解析、编码和 socket 行读写，目前函数体仍为 TODO。

### Server

- `Server`：监听、接受连接、维护在线用户、分发请求和广播消息。
- `Session`：一个 TCP 连接对象，保存 fd、登录状态和昵称。
- `OnlineRegistry`：昵称到 `Session*` 的映射，自身不加锁。
- `threadPool`：基于 pthread 的固定工作线程池，任务通过函数指针和参数传递。
- `ServerView`：服务端控制台输出。
- `AccountService`：账号服务接口。
- `SqliteAccountService`：V1.0 的 SQLite 账号服务，当前为接口和空壳。
- `Epoll`：预留的 epoll 事件接口，当前不接入服务端。

### Client

- `Client`：连接服务端，主线程输入，pthread 接收线程读取事件。
- `ClientView`：终端输出，不读取输入，也不访问 socket。

## 6 线程与锁

服务端当前设计：

```text
主线程：Server::run() -> accept 循环
threadPool 工作线程：serve_client()
```

约束：

- `read_line` 和 `accept` 不持有 `state_mutex_`。
- 所有名字带 `_locked` 的 Server 函数要求调用者先持有 `state_mutex_`。
- `OnlineRegistry` 自身不加锁，由 Server 在持有 `state_mutex_` 时调用。
- 线程池工作线程使用 pthread，任务队列使用函数指针和 `void*` 参数。

客户端：

- 主线程负责输入和发送。
- 接收线程负责读取服务端事件。
- 输出和登录状态由 `output_mutex_` 保护。
- 当前仍为空壳，尚未创建实际接收线程。

## 7 V1.0 命令

游客：

```text
/login alice
```

账号注册和登录：

```text
/register alice pass123
/login alice pass123
```

公聊：

```text
大家好
/say 大家好
```

私聊：

```text
/msg bob 你好
```

其他：

```text
/users
/help
/quit
```

`/help` 和 `/quit` 由客户端本地处理，不发送到服务端。

## 8 SQLite 账号

- `SqliteAccountService` 继承 `AccountService`。
- 服务端通过 `Server::set_account_service(AccountService*)` 注入账号服务。
- 服务端 `main()` 默认使用数据库文件 `chatroom.db`。
- 账号注册和登录的命令解析、数据库表结构和 SQL 操作仍为 TODO。
- 构建需要 SQLite3 开发库。

## 9 epoll 预留接口

`server/epoll/epoll.hpp` 定义：

```text
create()
add()
modify()
remove()
wait()
close()
```

它使用自定义的 `EpollEvent`，不直接把 Linux `epoll_event` 暴露给上层。后续可以在 `.cpp` 中使用 Linux `epoll_create1()`、`epoll_ctl()` 和 `epoll_wait()` 实现。V1.0 目前不调用该接口。

## 10 账号服务接口

```cpp
class AccountService {
public:
    virtual ~AccountService();
    virtual AccountResult register_account(...) = 0;
    virtual AccountResult authenticate(...) = 0;
    virtual bool username_exists(...) const = 0;
};
```

当前结果是普通枚举：

```text
ACCOUNT_OK
ACCOUNT_USERNAME_TAKEN
ACCOUNT_INVALID_CREDENTIALS
ACCOUNT_INVALID_INPUT
ACCOUNT_STORAGE_ERROR
```

## 11 注释约定

- `.hpp` 只保留必要的类说明和简短函数说明。
- `.cpp` 保存负责人、功能、参数和返回值说明。
- 目前除 `main()` 和少量初始化/赋值代码外，`.cpp` 函数体仍为空壳或 TODO。
- 注释中不使用中文句号和短横线。

## 12 后续实现顺序

1. 实现 `common/message.cpp` 的协议解析、编码、UTF8 校验和行读写。
2. 实现 pthread 线程池和 `Session`、`OnlineRegistry`。
3. 实现 `SqliteAccountService` 的数据库初始化和账号操作。
4. 实现 `Server` 的监听、登录、注册、公聊、私聊和在线列表。
5. 实现 `Client` 的连接、输入循环、接收线程和事件处理。
6. 联调游客登录、账号登录、单大厅和私聊。
7. 如需扩展高并发网络层，再实现 `Epoll` 接口并接入服务端。
