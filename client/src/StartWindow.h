#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <memory>

class GrpcBoardClient;

class StartWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit StartWindow(std::shared_ptr<GrpcBoardClient> client, QWidget* parent = nullptr);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    void setupUI();

    std::shared_ptr<GrpcBoardClient> grpc_client_;
    QPushButton* login_button_;
    QPushButton* register_button_;
};
