add_library(chatroom_common STATIC
    message.cpp
)

target_include_directories(chatroom_common
    PUBLIC
        ${PROJECT_SOURCE_DIR}
)
