#include "GrpcBoardClient.h"
#include <chrono>
#include <thread>

constexpr const char* SERVER_ADDRESS = "localhost:50051";

GrpcBoardClient::GrpcBoardClient() = default;

GrpcBoardClient::~GrpcBoardClient() {
    disconnect();
}

bool GrpcBoardClient::connectToServer() {
    if (connected_) {
        return true;
    }

    channel_ = grpc::CreateChannel(SERVER_ADDRESS, grpc::InsecureChannelCredentials());
    auth_stub_ = board::AuthService::NewStub(channel_);
    board_stub_ = board::BoardService::NewStub(channel_);
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(5);
    if (!channel_->WaitForConnected(deadline)) {
        channel_.reset();
        auth_stub_.reset();
        board_stub_.reset();
        return false;
    }

    connected_ = true;
    return true;
}

void GrpcBoardClient::disconnect() {
    if (!connected_) {
        return;
    }

    stopSubscribe();
    
    board_stub_.reset();
    auth_stub_.reset();
    channel_.reset();

    auth_token_.clear();
    user_id_.clear();
    connected_ = false;
}

GrpcBoardClient::AuthResult GrpcBoardClient::registerUser(
    const std::string& username, 
    const std::string& password) {
    
    if (!connectToServer()) {
        return {false, "Не удалось подключиться к серверу", "", ""};
    }

    board::RegisterRequest request;
    request.set_username(username);
    request.set_password(password);
    
    board::RegisterResponse response;
    grpc::ClientContext context;
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(10);
    context.set_deadline(deadline);
    
    grpc::Status status = auth_stub_->Register(&context, request, &response);
    
    if (!status.ok()) {
        return {false, "Ошибка связи с сервером: " + status.error_message(), "", ""};
    }
    
    if (response.success()) {
        auth_token_ = response.auth_token();
        user_id_ = response.user_id();
    }
    
    return {response.success(), response.message(), response.user_id(), response.auth_token()};
}

GrpcBoardClient::AuthResult GrpcBoardClient::login(
    const std::string& username,
    const std::string& password) {
    
    if (!connectToServer()) {
        return {false, "Не удалось подключиться к серверу", "", ""};
    }

    board::LoginRequest request;
    request.set_username(username);
    request.set_password(password);
    
    board::LoginResponse response;
    grpc::ClientContext context;
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(10);
    context.set_deadline(deadline);
    
    grpc::Status status = auth_stub_->Login(&context, request, &response);
    
    if (!status.ok()) {
        return {false, "Ошибка связи с сервером: " + status.error_message(), "", ""};
    }
    
    if (response.success()) {
        auth_token_ = response.auth_token();
        user_id_ = response.user_id();
    }
    
    return {response.success(), response.message(), response.user_id(), response.auth_token()};
}

void GrpcBoardClient::logout() {
    auth_token_.clear();
    user_id_.clear();
}

std::vector<board::BoardInfo> GrpcBoardClient::listBoards() {
    if (!connected_ || !isAuthenticated()) {
        return {};
    }

    board::ListBoardsRequest request;
    request.set_auth_token(auth_token_);
    
    board::ListBoardsResponse response;
    grpc::ClientContext context;
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(10);
    context.set_deadline(deadline);
    
    grpc::Status status = board_stub_->ListBoards(&context, request, &response);
    
    if (!status.ok()) {
        return {};
    }
    
    std::vector<board::BoardInfo> boards;
    boards.reserve(response.boards_size());
    for (int i = 0; i < response.boards_size(); ++i) {
        boards.push_back(response.boards(i));
    }
    
    return boards;
}

GrpcBoardClient::CreateBoardResult GrpcBoardClient::createBoard(const std::string& board_name) {
    if (!connected_ || !isAuthenticated()) {
        return {false, "Не подключено или не авторизовано", ""};
    }

    board::CreateBoardRequest request;
    request.set_auth_token(auth_token_);
    request.set_board_name(board_name);
    
    board::CreateBoardResponse response;
    grpc::ClientContext context;
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(10);
    context.set_deadline(deadline);
    
    grpc::Status status = board_stub_->CreateBoard(&context, request, &response);
    
    if (!status.ok()) {
        return {false, "Ошибка связи с сервером: " + status.error_message(), ""};
    }
    
    return {response.success(), response.message(), response.board_id()};
}

std::optional<board::BoardSnapshot> GrpcBoardClient::getSnapshot(const std::string& board_id) {
    if (!connected_) {
        return std::nullopt;
    }

    board::GetBoardSnapshotRequest request;
    request.set_board_id(board_id);
    
    board::BoardSnapshot response;
    grpc::ClientContext context;
    
    auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(10);
    context.set_deadline(deadline);
    
    grpc::Status status = board_stub_->GetBoardSnapshot(&context, request, &response);
    
    if (!status.ok()) {
        return std::nullopt;
    }
    
    return response;
}

void GrpcBoardClient::startSubscribe(const std::string& board_id,
                                     uint64_t from_version,
                                     EventCallback event_callback,
                                     ErrorCallback error_callback) {
    if (!connected_ || subscribe_thread_.joinable()) {
        return;
    }

    should_stop_ = false;
    subscribe_thread_ = std::thread([this, board_id, from_version,
                                     event_callback, error_callback]() {
        subscribeThreadFunc(board_id, from_version, event_callback, error_callback);
    });
}

void GrpcBoardClient::stopSubscribe() {
    should_stop_ = true;

    if (stream_context_) {
        stream_context_->TryCancel();
    }

    if (subscribe_thread_.joinable()) {
        subscribe_thread_.join();
    }

    stream_context_.reset();
}

void GrpcBoardClient::subscribeThreadFunc(const std::string& board_id,
                                         uint64_t from_version,
                                         EventCallback event_callback,
                                         ErrorCallback error_callback) {
    board::SubscribeBoardRequest request;
    request.set_board_id(board_id);
    request.set_from_board_version(from_version);
    
    stream_context_ = std::make_unique<grpc::ClientContext>();
    
    auto reader = board_stub_->SubscribeBoard(stream_context_.get(), request);
    
    board::BoardEvent event;
    while (!should_stop_ && reader->Read(&event)) {
        if (event_callback) {
            event_callback(event);
        }
    }
    
    if (!should_stop_) {
        grpc::Status status = reader->Finish();
        if (!status.ok() && error_callback) {
            error_callback("Stream ended: " + status.error_message());
        }
    }
}
