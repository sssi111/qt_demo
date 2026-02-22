#pragma once

#include <grpcpp/grpcpp.h>
#include <string>
#include <unordered_map>
#include <mutex>
#include "board.grpc.pb.h"

class AuthServiceImpl final : public board::AuthService::Service {
public:
    AuthServiceImpl();
    ~AuthServiceImpl() override;

    grpc::Status Register(
        grpc::ServerContext* context,
        const board::RegisterRequest* request,
        board::RegisterResponse* response) override;

    grpc::Status Login(
        grpc::ServerContext* context,
        const board::LoginRequest* request,
        board::LoginResponse* response) override;

    bool validateToken(const std::string& token, std::string& user_id);

private:
    struct UserData {
        std::string user_id;
        std::string username;
        std::string password_hash;
    };

    struct TokenData {
        std::string user_id;
        int64_t created_at_ms;
    };

    std::string generateToken();
    std::string generateUserId();

    std::mutex users_mutex_;
    std::mutex tokens_mutex_;
    std::unordered_map<std::string, UserData> users_;
    std::unordered_map<std::string, TokenData> tokens_;
    int user_counter_;
};
