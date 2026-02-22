#pragma once

#include <string>
#include <optional>
#include <functional>
#include <memory>
#include <atomic>
#include <thread>
#include <vector>

#include <grpcpp/grpcpp.h>
#include "board.grpc.pb.h"
#include "board.pb.h"

class GrpcBoardClient {
public:
    using EventCallback = std::function<void(const board::BoardEvent&)>;
    using ErrorCallback = std::function<void(const std::string&)>;

    struct AuthResult {
        bool success;
        std::string message;
        std::string user_id;
        std::string auth_token;
    };

    struct CreateBoardResult {
        bool success;
        std::string message;
        std::string board_id;
    };

    GrpcBoardClient();
    ~GrpcBoardClient();

    bool connectToServer();
    void disconnect();
    
    AuthResult registerUser(const std::string& username, const std::string& password);
    AuthResult login(const std::string& username, const std::string& password);
    void logout();
    
    std::vector<board::BoardInfo> listBoards();
    CreateBoardResult createBoard(const std::string& board_name);
    
    std::optional<board::BoardSnapshot> getSnapshot(const std::string& board_id);
    
    void startSubscribe(const std::string& board_id, 
                       uint64_t from_version,
                       EventCallback event_callback,
                       ErrorCallback error_callback);
    void stopSubscribe();

    bool isConnected() const { return connected_; }
    bool isAuthenticated() const { return !auth_token_.empty(); }
    const std::string& getAuthToken() const { return auth_token_; }

private:
    void subscribeThreadFunc(const std::string& board_id,
                            uint64_t from_version,
                            EventCallback event_callback,
                            ErrorCallback error_callback);

    std::atomic<bool> connected_{false};
    std::atomic<bool> should_stop_{false};
    std::thread subscribe_thread_;
    std::string auth_token_;
    std::string user_id_;

    std::shared_ptr<grpc::Channel> channel_;
    std::unique_ptr<board::AuthService::Stub> auth_stub_;
    std::unique_ptr<board::BoardService::Stub> board_stub_;
    std::unique_ptr<grpc::ClientContext> stream_context_;
};
