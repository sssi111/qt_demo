#include "BoardServiceImpl.h"
#include "AuthServiceImpl.h"
#include <chrono>
#include <thread>
#include <iostream>
#include <algorithm>

BoardServiceImpl::BoardServiceImpl(std::shared_ptr<AuthServiceImpl> auth_service)
    : auth_service_(auth_service)
    , board_counter_(1) {}

BoardServiceImpl::~BoardServiceImpl() = default;

std::string BoardServiceImpl::generateBoardId() {
    return "board_" + std::to_string(board_counter_++);
}

std::shared_ptr<BoardServiceImpl::BoardState> 
BoardServiceImpl::getOrCreateBoard(const std::string& board_id) {
    std::lock_guard<std::mutex> lock(boards_mutex_);
    
    auto it = boards_.find(board_id);
    if (it != boards_.end()) {
        return it->second;
    }
    
    auto board = std::make_shared<BoardState>();
    board->board_id = board_id;
    board->board_name = "Unknown Board";
    board->version = 0;
    auto now = std::chrono::system_clock::now();
    board->created_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    boards_[board_id] = board;
    
    return board;
}

grpc::Status BoardServiceImpl::ListBoards(
    grpc::ServerContext* context,
    const board::ListBoardsRequest* request,
    board::ListBoardsResponse* response) {
    
    std::string user_id;
    if (!auth_service_->validateToken(request->auth_token(), user_id)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "Invalid auth token");
    }
    
    std::cout << "ListBoards: user_id=" << user_id << std::endl;
    
    std::lock_guard<std::mutex> lock(boards_mutex_);
    
    auto user_boards_it = user_boards_.find(user_id);
    if (user_boards_it == user_boards_.end()) {
        return grpc::Status::OK;
    }
    
    for (const auto& board_id : user_boards_it->second) {
        auto board_it = boards_.find(board_id);
        if (board_it != boards_.end()) {
            auto* board_info = response->add_boards();
            board_info->set_board_id(board_it->second->board_id);
            board_info->set_board_name(board_it->second->board_name);
            board_info->set_board_version(board_it->second->version.load());
            board_info->set_created_at_ms(board_it->second->created_at_ms);
        }
    }
    
    std::cout << "Returned " << response->boards_size() << " boards" << std::endl;
    
    return grpc::Status::OK;
}

grpc::Status BoardServiceImpl::CreateBoard(
    grpc::ServerContext* context,
    const board::CreateBoardRequest* request,
    board::CreateBoardResponse* response) {
    
    std::string user_id;
    if (!auth_service_->validateToken(request->auth_token(), user_id)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "Invalid auth token");
    }
    
    std::string board_name = request->board_name();
    
    std::cout << "CreateBoard: user_id=" << user_id << ", board_name=" << board_name << std::endl;
    
    if (board_name.empty()) {
        response->set_success(false);
        response->set_message("Название доски не может быть пустым");
        return grpc::Status::OK;
    }
    
    std::lock_guard<std::mutex> lock(boards_mutex_);
    
    std::string board_id = generateBoardId();
    
    auto board = std::make_shared<BoardState>();
    board->board_id = board_id;
    board->board_name = board_name;
    board->owner_user_id = user_id;
    board->version = 0;
    auto now = std::chrono::system_clock::now();
    board->created_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    
    boards_[board_id] = board;
    user_boards_[user_id].push_back(board_id);
    
    response->set_success(true);
    response->set_message("Доска создана успешно");
    response->set_board_id(board_id);
    
    std::cout << "Board created: board_id=" << board_id << std::endl;
    
    return grpc::Status::OK;
}

grpc::Status BoardServiceImpl::GetBoardSnapshot(
    grpc::ServerContext* context,
    const board::GetBoardSnapshotRequest* request,
    board::BoardSnapshot* response) {
    
    if (request->board_id().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, 
                          "board_id is required");
    }

    auto board_state = getOrCreateBoard(request->board_id());
    
    response->set_board_id(board_state->board_id);
    response->set_board_version(board_state->version.load());
    
    std::cout << "GetBoardSnapshot: board_id=" << request->board_id() 
              << ", version=" << board_state->version.load() << std::endl;
    
    return grpc::Status::OK;
}

grpc::Status BoardServiceImpl::SubscribeBoard(
    grpc::ServerContext* context,
    const board::SubscribeBoardRequest* request,
    grpc::ServerWriter<board::BoardEvent>* writer) {
    
    if (request->board_id().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                          "board_id is required");
    }

    auto board_state = getOrCreateBoard(request->board_id());
    
    std::cout << "SubscribeBoard: board_id=" << request->board_id() 
              << ", from_version=" << request->from_board_version() << std::endl;

    while (!context->IsCancelled()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (context->IsCancelled()) {
            break;
        }

        uint64_t current_version = ++board_state->version;
        
        board::BoardEvent event;
        event.set_board_version(current_version);
        
        auto* heartbeat = event.mutable_heartbeat();
        auto now = std::chrono::system_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count();
        heartbeat->set_server_time_ms(ms);
        
        if (!writer->Write(event)) {
            std::cout << "Client disconnected: board_id=" << request->board_id() << std::endl;
            break;
        }
    }
    
    std::cout << "SubscribeBoard ended: board_id=" << request->board_id() << std::endl;
    
    return grpc::Status::OK;
}
