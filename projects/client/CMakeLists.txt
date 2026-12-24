# 客户端入口使用 pthread 接收线程，其他业务函数目前为空壳
add_executable(chatroom_client
    main.cpp
    client.cpp
    view/view.cpp
)

target_link_libraries(chatroom_client
    PRIVATE
        chatroom_common
        Threads::Threads
)
