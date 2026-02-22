#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QPlainTextEdit>
#include <memory>
#include "board.pb.h"

class GrpcBoardClient;

class BoardWindow : public QMainWindow {
    Q_OBJECT

public:
    BoardWindow(std::shared_ptr<GrpcBoardClient> client, 
                const board::BoardInfo& board_info,
                QWidget* parent = nullptr);
    ~BoardWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onDisconnectClicked();

private:
    void setupUI();
    void connectToBoard();
    void appendLog(const QString& message);
    void setStatus(const QString& status);

    std::shared_ptr<GrpcBoardClient> grpc_client_;
    board::BoardInfo board_info_;

    QPushButton* disconnect_button_;
    QLabel* status_label_;
    QLabel* board_name_label_;
    QPlainTextEdit* log_edit_;

    bool is_streaming_;
};
