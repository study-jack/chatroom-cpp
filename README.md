# C++ 网络聊天室

一个运行在 Linux 终端里的多人聊天室。用昵称就能进入大厅，和所有在线用户聊天，也可以指定一位用户私聊。客户端和服务端通过 TCP 传输 UTF-8 文本，支持中文。

**V1.0 正在联调** · [查看源码](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0/projects) · [需求文档](https://github.com/study-jack/chatroom-cpp/blob/doc/documents/需求文档.md) · [业务流程图](https://github.com/study-jack/chatroom-cpp/blob/doc/documents/preview-pic/业务流程图.png) · [反馈问题](https://github.com/study-jack/chatroom-cpp/issues)

> **第一次运行请下载 `dev-1.0.0` 分支。** 当前默认分支 `main` 只放项目介绍和仓库配置。找不到 `projects/` 目录时，请先检查分支。

## 在本机聊起来

准备三个终端。第一个运行服务端，另外两个分别运行 Alice 和 Bob 的客户端。

### 1. 获取源码并编译

在 Ubuntu 或 Debian 上，可以用下面的命令安装依赖。项目使用 C++98、CMake 3.16 及以上版本、POSIX 线程和 SQLite 3。

```bash
sudo apt-get update
sudo apt-get install -y git build-essential cmake libsqlite3-dev
```

首次下载时直接切到开发分支。

```bash
git clone --branch dev-1.0.0 https://github.com/study-jack/chatroom-cpp.git
cd chatroom-cpp
```

如果已经克隆过仓库，跳过上面的下载步骤。先保存本地改动，在仓库里依次运行 `git fetch origin`、`git switch dev-1.0.0` 和 `git pull --ff-only`。

进入仓库根目录，编译客户端和服务端。

```bash
cmake -S projects -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
```

### 2. 启动一个服务端和两个客户端

三个终端都进入 `chatroom-cpp` 目录。在**终端 1** 启动服务端，看到监听端口后保持运行。这次用内存数据库，退出服务端后测试账号会清空。

```bash
./build/chatroom_server 8888 :memory:
```

在**终端 2 和终端 3** 各执行一次下面的命令。

```bash
./build/chatroom_client 127.0.0.1 8888
```

看到 `[未登录] >>` 表示已经连上服务端。接下来在客户端中输入聊天命令，登录成功后提示符会变成 `[大厅] >>`。

### 3. 互发第一条消息

| 顺序 | 在哪个终端输入 | 输入内容 | 预期结果 |
| --- | --- | --- | --- |
| 1 | 终端 2 | `/login Alice` | Alice 进入大厅 |
| 2 | 终端 3 | `/login Bob` | Bob 进入大厅，Alice 收到上线通知 |
| 3 | 终端 2 | `大家好` | 两个客户端都看到 Alice 的公聊消息 |
| 4 | 终端 3 | `/msg Alice 收到` | Bob 和 Alice 都看到这条私聊 |
| 5 | 终端 2 | `/users` | 在线列表中有 Alice 和 Bob |
| 6 | 终端 3 | `/quit` | Bob 退出，Alice 收到下线通知 |

测试结束后，在剩余的客户端输入 `/quit`，再回到服务端终端按 `Ctrl+C` 结束进程。

## 多台电脑一起测试

**一间聊天室只需要一个服务端。** 所有客户端连接同一台服务器的同一个 TCP 端口。负责运行服务端的同学也可以另开一个客户端参与聊天。

假设服务端电脑在局域网中的地址是 `192.168.1.100`，其他同学将下方地址替换成实际可达的服务器地址。

```bash
./build/chatroom_client 192.168.1.100 8888
```

- `127.0.0.1` 始终指向运行客户端的电脑。在其他电脑上连接时，请改用服务端电脑的地址。
- 在不同网络中，可以通过虚拟局域网访问服务端。连接失败时，检查服务端是否正在监听、端口是否一致，以及防火墙是否允许测试网络访问该端口。
- 当前版本通过明文 TCP 传输消息和登录信息。请在可信的测试网络中使用虚构账号和测试密码，避免直接向公网开放服务端。

## 客户端命令

| 输入示例 | 作用 |
| --- | --- |
| `/login Alice` | 以游客身份登录，选择一个当前未被占用的昵称 |
| `/register Alice demo123` | 注册测试账号，注册成功后仍需登录 |
| `/login Alice demo123` | 使用账号和密码登录 |
| `大家好` 或 `/say 大家好` | 发送大厅消息 |
| `/msg Bob 你好` | 向在线用户 Bob 发送私聊 |
| `/users` | 查看在线用户和人数 |
| `/help` | 显示命令帮助 |
| `/quit` | 断开连接并退出客户端 |

昵称按 UTF-8 编码计为 1～32 字节，不能包含空白或控制字符。单条消息正文最多 1024 字节。

**保留测试账号**　将服务端启动命令换成 `./build/chatroom_server 8888 build/chatroom.db`，下次从同一路径启动即可复用账号。数据库用于保存账号，不保存聊天历史。请勿将数据库文件提交到仓库。

## 实现与测试进度

| 模块 | 职责 |
| --- | --- |
| [客户端](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0/projects/client) | 处理终端输入、接收服务端事件、显示聊天内容 |
| [公共协议](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0/projects/common) | 按行收发 TCP 消息，解析命令、编解码事件、校验 UTF-8 和长度 |
| [服务端](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0/projects/server) | 用 pthread 线程池处理连接，维护会话和在线列表，转发公聊与私聊 |
| [账号服务](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0/projects/server/account) | 使用 SQLite 保存账号和加盐密码哈希 |

[联调版本 `0cbf796`](https://github.com/study-jack/chatroom-cpp/commit/0cbf7963ef2cad4a7858f2864095af4bc9fc4514) 已在 Linux 本机完成 20 个客户端同时在线、中文群聊、私聊、在线列表和断线重登测试。

**已知限制**　当某个客户端长时间不读取消息、发送缓冲区积满时，其他用户的请求和服务端停服都可能被阻塞。当前聊天流程仍使用阻塞式收发。epoll 模块尚未接入事件循环，接入前还需要补齐就绪事件的文件描述符。

## 分支与协作

| 分支 | 用途 |
| --- | --- |
| [`main`](https://github.com/study-jack/chatroom-cpp/tree/main) | 仓库首页、项目介绍和基础配置 |
| [`dev-1.0.0`](https://github.com/study-jack/chatroom-cpp/tree/dev-1.0.0) | V1.0 功能集成、编译和联调 |
| [`doc`](https://github.com/study-jack/chatroom-cpp/tree/doc) | 需求文档和业务流程图 |
| [`arch`](https://github.com/study-jack/chatroom-cpp/tree/arch) | 工程目录与基础架构 |

开发新功能时，从最新的 `dev-1.0.0` 创建独立分支。提交 [Pull Request](https://github.com/study-jack/chatroom-cpp/pulls) 时，将目标分支选为 `dev-1.0.0`，写明改动范围、测试步骤和结果。更新仓库首页时，目标分支选 `main`。

## 项目成员

| [<img src="https://github.com/study-jack.png?size=96" width="44" alt="study-jack">](https://github.com/study-jack) | [<img src="https://github.com/DuanYY-399.png?size=96" width="44" alt="DuanYY-399">](https://github.com/DuanYY-399) | [<img src="https://github.com/hjxyzhy-cloud.png?size=96" width="44" alt="hjxyzhy-cloud">](https://github.com/hjxyzhy-cloud) | [<img src="https://github.com/jjjinlh.png?size=96" width="44" alt="jjjinlh">](https://github.com/jjjinlh) | [<img src="https://github.com/lanlan4544.png?size=96" width="44" alt="lanlan4544">](https://github.com/lanlan4544) | [<img src="https://github.com/Qingzj666.png?size=96" width="44" alt="Qingzj666">](https://github.com/Qingzj666) |
|:---:|:---:|:---:|:---:|:---:|:---:|
| [study-jack](https://github.com/study-jack) | [DuanYY-399](https://github.com/DuanYY-399) | [hjxyzhy-cloud](https://github.com/hjxyzhy-cloud) | [jjjinlh](https://github.com/jjjinlh) | [lanlan4544](https://github.com/lanlan4544) | [Qingzj666](https://github.com/Qingzj666) |

感谢 [Erlhism](https://github.com/Erlhism) 在 [PR #8](https://github.com/study-jack/chatroom-cpp/pull/8) 中实现客户端的 TCP 连接、消息收发和退出流程。
