# 服务端入口、账号服务和预留 epoll 接口
add_executable(chatroom_server
    main.cpp
    server.cpp
    threadpool/threadPool.cpp
    view/view.cpp
    session/session.cpp
    onlineregistry/onlineRegistry.cpp
    account/accountService.cpp
    account/sqliteAccountService.cpp
    epoll/epoll.cpp
)

target_link_libraries(chatroom_server
    PRIVATE
        chatroom_common
        Threads::Threads
        ${CHATROOM_SQLITE_TARGET}
)
