#include "BoardListWindow.h"
#include "BoardWindow.h"
#include "GrpcBoardClient.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QDateTime>

BoardListWindow::BoardListWindow(std::shared_ptr<GrpcBoardClient> client, QWidget* parent)
    : QMainWindow(parent)
    , grpc_client_(client) {
    setupUI();
    loadBoards();
}

BoardListWindow::~BoardListWindow() = default;

void BoardListWindow::setupUI() {
    setWindowTitle("Мои доски");
    resize(600, 500);

    auto* central_widget = new QWidget(this);
    setCentralWidget(central_widget);

    auto* layout = new QVBoxLayout(central_widget);
    layout->setSpacing(15);
    layout->setContentsMargins(20, 20, 20, 20);

    auto* header_layout = new QHBoxLayout();
    
    auto* title_label = new QLabel("Доступные доски", this);
    QFont title_font = title_label->font();
    title_font.setPointSize(16);
    title_font.setBold(true);
    title_label->setFont(title_font);
    header_layout->addWidget(title_label);
    
    header_layout->addStretch();
    
    logout_button_ = new QPushButton("Выйти", this);
    logout_button_->setMaximumWidth(100);
    header_layout->addWidget(logout_button_);

    layout->addLayout(header_layout);

    board_list_ = new QListWidget(this);
    board_list_->setSelectionMode(QAbstractItemView::SingleSelection);
    board_list_->setStyleSheet(
        "QListWidget {"
        "  border: 1px solid #CCCCCC;"
        "  border-radius: 5px;"
        "  background-color: white;"
        "}"
        "QListWidget::item {"
        "  padding: 10px;"
        "  border-bottom: 1px solid #EEEEEE;"
        "}"
        "QListWidget::item:hover {"
        "  background-color: #F0F0F0;"
        "}"
        "QListWidget::item:selected {"
        "  background-color: #007AFF;"
        "  color: white;"
        "}"
    );
    layout->addWidget(board_list_);

    status_label_ = new QLabel("Дважды кликните на доску для открытия", this);
    status_label_->setStyleSheet("color: gray;");
    layout->addWidget(status_label_);

    auto* button_layout = new QHBoxLayout();
    
    refresh_button_ = new QPushButton("Обновить список", this);
    refresh_button_->setMinimumHeight(40);
    button_layout->addWidget(refresh_button_);

    create_button_ = new QPushButton("Создать новую доску", this);
    create_button_->setMinimumHeight(40);
    create_button_->setStyleSheet(
        "QPushButton {"
        "  background-color: #34C759;"
        "  color: white;"
        "  border-radius: 8px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #28A745;"
        "}"
    );
    button_layout->addWidget(create_button_);

    layout->addLayout(button_layout);

    connect(refresh_button_, &QPushButton::clicked, this, &BoardListWindow::onRefreshClicked);
    connect(create_button_, &QPushButton::clicked, this, &BoardListWindow::onCreateBoardClicked);
    connect(logout_button_, &QPushButton::clicked, this, &BoardListWindow::onLogoutClicked);
    connect(board_list_, &QListWidget::itemDoubleClicked, this, &BoardListWindow::onBoardDoubleClicked);
}

void BoardListWindow::loadBoards() {
    auto boards = grpc_client_->listBoards();
    updateBoardList(boards);
}

void BoardListWindow::updateBoardList(const std::vector<board::BoardInfo>& boards) {
    boards_ = boards;
    board_list_->clear();

    if (boards.empty()) {
        status_label_->setText("У вас пока нет досок. Создайте первую!");
        return;
    }

    status_label_->setText(QString("Найдено досок: %1. Дважды кликните для открытия.").arg(boards.size()));

    for (const auto& board_info : boards) {
        QString board_text = QString("%1 (версия: %2)")
            .arg(QString::fromStdString(board_info.board_name()))
            .arg(board_info.board_version());
        
        auto* item = new QListWidgetItem(board_text, board_list_);
        item->setData(Qt::UserRole, QString::fromStdString(board_info.board_id()));
    }
}

void BoardListWindow::onRefreshClicked() {
    status_label_->setText("Обновление...");
    refresh_button_->setEnabled(false);
    
    loadBoards();
    
    refresh_button_->setEnabled(true);
}

void BoardListWindow::onCreateBoardClicked() {
    bool ok;
    QString board_name = QInputDialog::getText(
        this,
        "Создать доску",
        "Введите название доски:",
        QLineEdit::Normal,
        "",
        &ok
    );

    if (!ok || board_name.trimmed().isEmpty()) {
        return;
    }

    board_name = board_name.trimmed();
    create_button_->setEnabled(false);

    auto result = grpc_client_->createBoard(board_name.toStdString());

    create_button_->setEnabled(true);

    if (result.success) {
        QMessageBox::information(this, "Успех", 
            QString("Доска '%1' успешно создана!").arg(board_name));
        loadBoards();
    } else {
        QMessageBox::critical(this, "Ошибка", 
            QString::fromStdString(result.message));
    }
}

void BoardListWindow::onBoardDoubleClicked(QListWidgetItem* item) {
    if (!item) {
        return;
    }

    QString board_id = item->data(Qt::UserRole).toString();
    
    auto it = std::find_if(boards_.begin(), boards_.end(),
        [&board_id](const board::BoardInfo& b) {
            return QString::fromStdString(b.board_id()) == board_id;
        });

    if (it == boards_.end()) {
        return;
    }

    auto board_window = std::make_unique<BoardWindow>(grpc_client_, *it);
    board_window->show();
    board_windows_.push_back(std::move(board_window));
}

void BoardListWindow::onLogoutClicked() {
    auto reply = QMessageBox::question(
        this,
        "Выход",
        "Вы уверены, что хотите выйти?",
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        grpc_client_->logout();
        close();
    }
}
