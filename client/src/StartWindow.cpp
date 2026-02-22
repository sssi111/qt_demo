#include "StartWindow.h"
#include "AuthDialog.h"
#include "RegisterDialog.h"
#include "BoardListWindow.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QMessageBox>

StartWindow::StartWindow(std::shared_ptr<GrpcBoardClient> client, QWidget* parent)
    : QMainWindow(parent)
    , grpc_client_(client) {
    setupUI();
}

void StartWindow::setupUI() {
    setWindowTitle("Board - Авторизация");
    setFixedSize(400, 300);

    auto* central_widget = new QWidget(this);
    setCentralWidget(central_widget);

    auto* layout = new QVBoxLayout(central_widget);
    layout->setSpacing(20);
    layout->setContentsMargins(50, 50, 50, 50);

    auto* title_label = new QLabel("Онлайн-доска с виджетами", this);
    title_label->setAlignment(Qt::AlignCenter);
    QFont title_font = title_label->font();
    title_font.setPointSize(18);
    title_font.setBold(true);
    title_label->setFont(title_font);
    layout->addWidget(title_label);

    auto* subtitle_label = new QLabel("Добро пожаловать!", this);
    subtitle_label->setAlignment(Qt::AlignCenter);
    subtitle_label->setStyleSheet("color: gray;");
    layout->addWidget(subtitle_label);

    layout->addStretch();

    login_button_ = new QPushButton("Авторизация", this);
    login_button_->setMinimumHeight(50);
    login_button_->setStyleSheet(
        "QPushButton {"
        "  background-color: #007AFF;"
        "  color: white;"
        "  border-radius: 8px;"
        "  font-size: 16px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #0051D5;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #003D99;"
        "}"
    );
    layout->addWidget(login_button_);

    register_button_ = new QPushButton("Регистрация", this);
    register_button_->setMinimumHeight(50);
    register_button_->setStyleSheet(
        "QPushButton {"
        "  background-color: #34C759;"
        "  color: white;"
        "  border-radius: 8px;"
        "  font-size: 16px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #28A745;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #1E7E34;"
        "}"
    );
    layout->addWidget(register_button_);

    layout->addStretch();

    connect(login_button_, &QPushButton::clicked, this, &StartWindow::onLoginClicked);
    connect(register_button_, &QPushButton::clicked, this, &StartWindow::onRegisterClicked);
}

void StartWindow::onLoginClicked() {
    AuthDialog dialog(grpc_client_, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        auto* board_list_window = new BoardListWindow(grpc_client_);
        board_list_window->show();
        close();
    }
}

void StartWindow::onRegisterClicked() {
    RegisterDialog dialog(grpc_client_, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        auto* board_list_window = new BoardListWindow(grpc_client_);
        board_list_window->show();
        close();
    }
}
