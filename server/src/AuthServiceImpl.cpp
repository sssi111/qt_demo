#include "AuthServiceImpl.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <iostream>

AuthServiceImpl::AuthServiceImpl() : user_counter_(1) {}

AuthServiceImpl::~AuthServiceImpl() = default;

std::string AuthServiceImpl::generateToken() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    
    std::stringstream ss;
    ss << "token_";
    for (int i = 0; i < 32; ++i) {
        ss << std::hex << dis(gen);
    }
    return ss.str();
}

std::string AuthServiceImpl::generateUserId() {
    return "user_" + std::to_string(user_counter_++);
}

grpc::Status AuthServiceImpl::Register(
    grpc::ServerContext* context,
    const board::RegisterRequest* request,
    board::RegisterResponse* response) {
    
    std::string username = request->username();
    std::string password = request->password();
    
    std::cout << "Register request: username=" << username << std::endl;
    
    if (username.empty() || password.empty()) {
        response->set_success(false);
        response->set_message("Логин и пароль обязательны");
        return grpc::Status::OK;
    }
    
    if (username.length() < 3) {
        response->set_success(false);
        response->set_message("Логин должен быть не менее 3 символов");
        return grpc::Status::OK;
    }
    
    if (password.length() < 4) {
        response->set_success(false);
        response->set_message("Пароль должен быть не менее 4 символов");
        return grpc::Status::OK;
    }
    
    {
        std::lock_guard<std::mutex> lock(users_mutex_);
        
        auto it = std::find_if(users_.begin(), users_.end(),
            [&username](const auto& pair) {
                return pair.second.username == username;
            });
        
        if (it != users_.end()) {
            response->set_success(false);
            response->set_message("Пользователь с таким именем уже существует");
            return grpc::Status::OK;
        }
        
        std::string user_id = generateUserId();
        UserData user_data;
        user_data.user_id = user_id;
        user_data.username = username;
        user_data.password_hash = password;
        
        users_[user_id] = user_data;
        
        std::string token = generateToken();
        
        {
            std::lock_guard<std::mutex> token_lock(tokens_mutex_);
            TokenData token_data;
            token_data.user_id = user_id;
            auto now = std::chrono::system_clock::now();
            token_data.created_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();
            tokens_[token] = token_data;
        }
        
        response->set_success(true);
        response->set_message("Регистрация успешна");
        response->set_user_id(user_id);
        response->set_auth_token(token);
        
        std::cout << "User registered: user_id=" << user_id << ", username=" << username << std::endl;
    }
    
    return grpc::Status::OK;
}

grpc::Status AuthServiceImpl::Login(
    grpc::ServerContext* context,
    const board::LoginRequest* request,
    board::LoginResponse* response) {
    
    std::string username = request->username();
    std::string password = request->password();
    
    std::cout << "Login request: username=" << username << std::endl;
    
    if (username.empty() || password.empty()) {
        response->set_success(false);
        response->set_message("Логин и пароль обязательны");
        return grpc::Status::OK;
    }
    
    {
        std::lock_guard<std::mutex> lock(users_mutex_);
        
        auto it = std::find_if(users_.begin(), users_.end(),
            [&username, &password](const auto& pair) {
                return pair.second.username == username && 
                       pair.second.password_hash == password;
            });
        
        if (it == users_.end()) {
            response->set_success(false);
            response->set_message("Неверный логин или пароль");
            return grpc::Status::OK;
        }
        
        std::string user_id = it->second.user_id;
        std::string token = generateToken();
        
        {
            std::lock_guard<std::mutex> token_lock(tokens_mutex_);
            TokenData token_data;
            token_data.user_id = user_id;
            auto now = std::chrono::system_clock::now();
            token_data.created_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();
            tokens_[token] = token_data;
        }
        
        response->set_success(true);
        response->set_message("Авторизация успешна");
        response->set_user_id(user_id);
        response->set_auth_token(token);
        
        std::cout << "User logged in: user_id=" << user_id << ", username=" << username << std::endl;
    }
    
    return grpc::Status::OK;
}

bool AuthServiceImpl::validateToken(const std::string& token, std::string& user_id) {
    std::lock_guard<std::mutex> lock(tokens_mutex_);
    
    auto it = tokens_.find(token);
    if (it == tokens_.end()) {
        return false;
    }
    
    user_id = it->second.user_id;
    return true;
}
