cmake_minimum_required(VERSION 3.20)
project(BoardClientDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

set(PROTO_FILE ${CMAKE_CURRENT_SOURCE_DIR}/proto/board.proto)
set(PROTO_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

file(MAKE_DIRECTORY ${PROTO_BINARY_DIR})

set(PROTO_SRCS "${PROTO_BINARY_DIR}/board.pb.cc")
set(PROTO_HDRS "${PROTO_BINARY_DIR}/board.pb.h")
set(GRPC_SRCS "${PROTO_BINARY_DIR}/board.grpc.pb.cc")
set(GRPC_HDRS "${PROTO_BINARY_DIR}/board.grpc.pb.h")

add_custom_command(
    OUTPUT ${PROTO_SRCS} ${PROTO_HDRS} ${GRPC_SRCS} ${GRPC_HDRS}
    COMMAND protobuf::protoc
    ARGS --grpc_out=${PROTO_BINARY_DIR}
         --cpp_out=${PROTO_BINARY_DIR}
         --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
         -I${CMAKE_CURRENT_SOURCE_DIR}/proto
         ${PROTO_FILE}
    DEPENDS ${PROTO_FILE}
    COMMENT "Generating protobuf and gRPC code from board.proto"
)

add_library(proto_generated STATIC
    ${PROTO_SRCS}
    ${GRPC_SRCS}
)

target_include_directories(proto_generated PUBLIC
    ${PROTO_BINARY_DIR}
)

target_link_libraries(proto_generated PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

add_subdirectory(client)
add_subdirectory(server)
