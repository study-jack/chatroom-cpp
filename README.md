# C++ 网络聊天室

我们正在用 C++17 和 TCP 开发一个多人终端聊天室。第一版计划支持昵称登录、大厅群聊、私聊、在线列表和上下线通知。

[需求文档](https://github.com/study-jack/chatroom-cpp/blob/main/documents/需求文档.md) · [任务与问题](https://github.com/study-jack/chatroom-cpp/issues) · [代码评审](https://github.com/study-jack/chatroom-cpp/pulls)

> **当前进度**　已搭好项目目录，需求文档已有初稿。客户端和服务端尚未实现，暂时无法运行。
>
> **下一步**　启动一个服务端，连接两个客户端。两人各发一句话，确认对方都能收到。

## 项目成员

| [<img src="https://github.com/study-jack.png?size=96" width="44" alt="study-jack">](https://github.com/study-jack) | [<img src="https://github.com/DuanYY-399.png?size=96" width="44" alt="DuanYY-399">](https://github.com/DuanYY-399) | [<img src="https://github.com/hjxyzhy-cloud.png?size=96" width="44" alt="hjxyzhy-cloud">](https://github.com/hjxyzhy-cloud) | [<img src="https://github.com/jjjinlh.png?size=96" width="44" alt="jjjinlh">](https://github.com/jjjinlh) | [<img src="https://github.com/lanlan4544.png?size=96" width="44" alt="lanlan4544">](https://github.com/lanlan4544) | [<img src="https://github.com/Qingzj666.png?size=96" width="44" alt="Qingzj666">](https://github.com/Qingzj666) |
|:---:|:---:|:---:|:---:|:---:|:---:|
| [study-jack](https://github.com/study-jack) | [DuanYY-399](https://github.com/DuanYY-399) | [hjxyzhy-cloud](https://github.com/hjxyzhy-cloud) | [jjjinlh](https://github.com/jjjinlh) | [lanlan4544](https://github.com/lanlan4544) | [Qingzj666](https://github.com/Qingzj666) |

## 从哪里开始

| 目录 | 用途 |
| --- | --- |
| [projects/server](https://github.com/study-jack/chatroom-cpp/tree/main/projects/server) | 服务端负责接收连接、管理在线用户、转发消息。 |
| [projects/client](https://github.com/study-jack/chatroom-cpp/tree/main/projects/client) | 客户端负责连接服务器、读取键盘输入、显示消息。 |
| [projects/common](https://github.com/study-jack/chatroom-cpp/tree/main/projects/common) | 存放两端共用的消息格式和处理代码。 |
| [documents](https://github.com/study-jack/chatroom-cpp/tree/main/documents) | 存放需求文档、架构设计、通信协议、开发记录和测试记录。 |

## 参与开发

第一次下载项目，在终端运行以下命令。

```bash
git clone https://github.com/study-jack/chatroom-cpp.git
cd chatroom-cpp
```

每次开始新任务，先同步 `main`，再创建自己的分支。完成后推送分支，在 GitHub 上发起合并请求（Pull Request），写清改了什么、如何验证。
