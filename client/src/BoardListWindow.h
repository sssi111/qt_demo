#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QListWidget>
#include <QLabel>
#include <memory>
#include <vector>
#include "board.pb.h"

class GrpcBoardClient;
class BoardWindow;

class BoardListWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit BoardListWindow(std::shared_ptr<GrpcBoardClient> client, QWidget* parent = nullptr);
    ~BoardListWindow() override;

private slots:
    void onRefreshClicked();
    void onCreateBoardClicked();
    void onBoardDoubleClicked(QListWidgetItem* item);
    void onLogoutClicked();

private:
    void setupUI();
    void loadBoards();
    void updateBoardList(const std::vector<board::BoardInfo>& boards);

    std::shared_ptr<GrpcBoardClient> grpc_client_;
    QListWidget* board_list_;
    QPushButton* refresh_button_;
    QPushButton* create_button_;
    QPushButton* logout_button_;
    QLabel* status_label_;

    std::vector<board::BoardInfo> boards_;
    std::vector<std::unique_ptr<BoardWindow>> board_windows_;
};
