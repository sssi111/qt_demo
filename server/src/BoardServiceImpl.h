#pragma once

#include <grpcpp/grpcpp.h>
#include <atomic>
#include <unordered_map>
#include <vector>
#include <mutex>
#include "board.grpc.pb.h"

class AuthServiceImpl;

class BoardServiceImpl final : public board::BoardService::Service {
public:
    explicit BoardServiceImpl(std::shared_ptr<AuthServiceImpl> auth_service);
    ~BoardServiceImpl() override;

    grpc::Status ListBoards(
        grpc::ServerContext* context,
        const board::ListBoardsRequest* request,
        board::ListBoardsResponse* response) override;

    grpc::Status CreateBoard(
        grpc::ServerContext* context,
        const board::CreateBoardRequest* request,
        board::CreateBoardResponse* response) override;

    grpc::Status GetBoardSnapshot(
        grpc::ServerContext* context,
        const board::GetBoardSnapshotRequest* request,
        board::BoardSnapshot* response) override;

    grpc::Status SubscribeBoard(
        grpc::ServerContext* context,
        const board::SubscribeBoardRequest* request,
        grpc::ServerWriter<board::BoardEvent>* writer) override;

private:
    struct BoardState {
        std::string board_id;
        std::string board_name;
        std::string owner_user_id;
        std::atomic<uint64_t> version{0};
        int64_t created_at_ms;
    };

    std::shared_ptr<BoardState> getOrCreateBoard(const std::string& board_id);
    std::string generateBoardId();

    std::shared_ptr<AuthServiceImpl> auth_service_;
    std::mutex boards_mutex_;
    std::unordered_map<std::string, std::shared_ptr<BoardState>> boards_;
    std::unordered_map<std::string, std::vector<std::string>> user_boards_;
    int board_counter_;
};
