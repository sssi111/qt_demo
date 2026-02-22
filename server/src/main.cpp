#include <iostream>
#include <memory>
#include <string>
#include <csignal>
#include <grpcpp/grpcpp.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>
#include "AuthServiceImpl.h"
#include "BoardServiceImpl.h"

std::unique_ptr<grpc::Server> g_server;

void signalHandler(int signal) {
    std::cout << "\nShutting down server..." << std::endl;
    if (g_server) {
        g_server->Shutdown();
    }
}

void runServer(const std::string& server_address) {
    auto auth_service = std::make_shared<AuthServiceImpl>();
    BoardServiceImpl board_service(auth_service);

    grpc::EnableDefaultHealthCheckService(true);
    grpc::reflection::InitProtoReflectionServerBuilderPlugin();
    
    grpc::ServerBuilder builder;
    
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(auth_service.get());
    builder.RegisterService(&board_service);
    
    g_server = builder.BuildAndStart();
    
    if (!g_server) {
        std::cerr << "Failed to start server" << std::endl;
        return;
    }
    
    std::cout << "Board gRPC Server started" << std::endl;
    std::cout << "Listening on " << server_address << std::endl;
    std::cout << "Services: AuthService, BoardService" << std::endl;
    std::cout << "Press Ctrl+C to stop" << std::endl;
    
    g_server->Wait();
    
    std::cout << "Server stopped" << std::endl;
}

int main(int argc, char* argv[]) {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    std::string server_address = "0.0.0.0:50051";
    
    if (argc > 1) {
        server_address = argv[1];
    }
    
    std::cout << "Starting Board gRPC Server..." << std::endl;
    runServer(server_address);
    
    return 0;
}
