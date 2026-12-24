# C++ 网络聊天室

我们正在用 C++17 和 TCP 开发一个多人终端聊天室。第一版计划支持昵称登录、大厅群聊、私聊、在线列表和上下线通知。

[需求文档](https://github.com/study-jack/chatroom-cpp/blob/doc/documents/需求文档.md) · [任务与问题](https://github.com/study-jack/chatroom-cpp/issues) · [代码评审](https://github.com/study-jack/chatroom-cpp/pulls)

> **当前进度**　已搭好项目目录，需求文档已有初稿。客户端和服务端尚未实现，暂时无法运行。
>
> **下一步**　启动一个服务端，连接两个客户端。两人各发一句话，确认对方都能收到。

## 项目成员

| [<img src="https://github.com/study-jack.png?size=96" width="44" alt="study-jack">](https://github.com/study-jack) | [<img src="https://github.com/DuanYY-399.png?size=96" width="44" alt="DuanYY-399">](https://github.com/DuanYY-399) | [<img src="https://github.com/hjxyzhy-cloud.png?size=96" width="44" alt="hjxyzhy-cloud">](https://github.com/hjxyzhy-cloud) | [<img src="https://github.com/jjjinlh.png?size=96" width="44" alt="jjjinlh">](https://github.com/jjjinlh) | [<img src="https://github.com/lanlan4544.png?size=96" width="44" alt="lanlan4544">](https://github.com/lanlan4544) | [<img src="https://github.com/Qingzj666.png?size=96" width="44" alt="Qingzj666">](https://github.com/Qingzj666) |
|:---:|:---:|:---:|:---:|:---:|:---:|
| [study-jack](https://github.com/study-jack) | [DuanYY-399](https://github.com/DuanYY-399) | [hjxyzhy-cloud](https://github.com/hjxyzhy-cloud) | [jjjinlh](https://github.com/jjjinlh) | [lanlan4544](https://github.com/lanlan4544) | [Qingzj666](https://github.com/Qingzj666) |

## 仓库分支说明

| 分支 | 用途 |
| --- | --- |
| [main](https://github.com/study-jack/chatroom-cpp/tree/main) | 默认分支，维护项目介绍及仓库基础配置 |
| [doc](https://github.com/study-jack/chatroom-cpp/tree/doc) | 文档分支，维护需求文档、产品原型、通信协议等项目文档 |
| [arch](https://github.com/study-jack/chatroom-cpp/tree/arch) | 架构分支，维护项目工程结构及基础架构代码 |

## 参与开发

第一次下载项目，在终端运行以下命令。

```bash
git clone https://github.com/study-jack/chatroom-cpp.git
cd chatroom-cpp
```

### 协作规范

- 开始任务前，切换到对应的基础分支并拉取最新代码。
- 根据任务创建独立的开发分支。
- 完成任务后提交代码并推送至远程仓库。
- 通过 Pull Request（PR）将修改合并至对应的目标分支。
- 合并完成后，确认无后续任务再清理临时分支。
