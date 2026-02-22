set(CLIENT_SOURCES
    src/main.cpp
    src/StartWindow.cpp
    src/StartWindow.h
    src/AuthDialog.cpp
    src/AuthDialog.h
    src/RegisterDialog.cpp
    src/RegisterDialog.h
    src/BoardListWindow.cpp
    src/BoardListWindow.h
    src/BoardWindow.cpp
    src/BoardWindow.h
    src/GrpcBoardClient.cpp
    src/GrpcBoardClient.h
)

add_executable(board_client_demo ${CLIENT_SOURCES})

target_link_libraries(board_client_demo PRIVATE
    Qt6::Widgets
    proto_generated
)

target_include_directories(board_client_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(board_client_demo PROPERTIES
    AUTOMOC ON
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE OFF
)
