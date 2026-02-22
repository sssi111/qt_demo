set(SERVER_SOURCES
    src/main.cpp
    src/AuthServiceImpl.cpp
    src/AuthServiceImpl.h
    src/BoardServiceImpl.cpp
    src/BoardServiceImpl.h
)

add_executable(board_server ${SERVER_SOURCES})

target_link_libraries(board_server PRIVATE
    proto_generated
    gRPC::grpc++_reflection
)

target_include_directories(board_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
