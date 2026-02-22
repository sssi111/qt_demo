#include "BoardWindow.h"
#include "GrpcBoardClient.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>
#include <QMetaObject>
#include <QMessageBox>

BoardWindow::BoardWindow(std::shared_ptr<GrpcBoardClient> client,
                         const board::BoardInfo& board_info,
                         QWidget* parent)
    : QMainWindow(parent)
    , grpc_client_(client)
    , board_info_(board_info)
    , is_streaming_(false) {
    setupUI();
    connectToBoard();
}

BoardWindow::~BoardWindow() {
    if (grpc_client_ && is_streaming_) {
        grpc_client_->stopSubscribe();
    }
}

void BoardWindow::closeEvent(QCloseEvent* event) {
    if (grpc_client_ && is_streaming_) {
        grpc_client_->stopSubscribe();
    }
    QMainWindow::closeEvent(event);
}

void BoardWindow::setupUI() {
    setWindowTitle(QString("Доска: %1").arg(QString::fromStdString(board_info_.board_name())));
    resize(900, 700);

    auto* central_widget = new QWidget(this);
    setCentralWidget(central_widget);

    auto* layout = new QVBoxLayout(central_widget);
    layout->setSpacing(15);
    layout->setContentsMargins(20, 20, 20, 20);

    auto* header_layout = new QHBoxLayout();
    
    board_name_label_ = new QLabel(QString::fromStdString(board_info_.board_name()), this);
    QFont title_font = board_name_label_->font();
    title_font.setPointSize(18);
    title_font.setBold(true);
    board_name_label_->setFont(title_font);
    header_layout->addWidget(board_name_label_);

    header_layout->addStretch();

    status_label_ = new QLabel("Подключение...", this);
    status_label_->setStyleSheet("QLabel { font-weight: bold; color: #007AFF; }");
    header_layout->addWidget(status_label_);

    disconnect_button_ = new QPushButton("Закрыть", this);
    disconnect_button_->setMaximumWidth(100);
    header_layout->addWidget(disconnect_button_);

    layout->addLayout(header_layout);

    auto* canvas_group = new QGroupBox("Холст (будет реализовано)", this);
    auto* canvas_layout = new QVBoxLayout(canvas_group);
    auto* placeholder = new QLabel("Здесь будет интерактивная доска с виджетами", this);
    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setStyleSheet("color: gray; font-size: 14px;");
    placeholder->setMinimumHeight(200);
    canvas_layout->addWidget(placeholder);
    layout->addWidget(canvas_group);

    auto* log_group = new QGroupBox("Лог событий", this);
    auto* log_layout = new QVBoxLayout(log_group);
    
    log_edit_ = new QPlainTextEdit(this);
    log_edit_->setReadOnly(true);
    log_edit_->setMaximumBlockCount(500);
    log_edit_->setMaximumHeight(200);
    log_layout->addWidget(log_edit_);

    layout->addWidget(log_group);

    connect(disconnect_button_, &QPushButton::clicked, this, &BoardWindow::onDisconnectClicked);
}

void BoardWindow::connectToBoard() {
    std::string board_id = board_info_.board_id();
    
    appendLog(QString("Подключение к доске: %1").arg(QString::fromStdString(board_id)));

    auto snapshot = grpc_client_->getSnapshot(board_id);
    
    if (snapshot) {
        appendLog(QString("Snapshot получен: board_id=%1, version=%2")
                     .arg(QString::fromStdString(snapshot->board_id()))
                     .arg(snapshot->board_version()));
        setStatus("Подключено");
    } else {
        appendLog("Ошибка получения snapshot");
        setStatus("Ошибка");
        return;
    }

    appendLog("Запуск потока событий...");
    setStatus("Streaming");
    is_streaming_ = true;

    uint64_t from_version = snapshot->board_version();

    auto event_callback = [this](const board::BoardEvent& event) {
        QMetaObject::invokeMethod(this, [this, event]() {
            if (event.has_heartbeat()) {
                const auto& hb = event.heartbeat();
                QDateTime time = QDateTime::fromMSecsSinceEpoch(hb.server_time_ms());
                appendLog(QString("❤️ Heartbeat: version=%1, time=%2")
                             .arg(event.board_version())
                             .arg(time.toString("HH:mm:ss")));
            }
        }, Qt::QueuedConnection);
    };

    auto error_callback = [this](const std::string& error) {
        QMetaObject::invokeMethod(this, [this, error]() {
            appendLog("Ошибка стрима: " + QString::fromStdString(error));
            setStatus("Ошибка");
            is_streaming_ = false;
        }, Qt::QueuedConnection);
    };

    grpc_client_->startSubscribe(board_id, from_version, event_callback, error_callback);
}

void BoardWindow::appendLog(const QString& message) {
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    log_edit_->appendPlainText(QString("[%1] %2").arg(timestamp, message));
}

void BoardWindow::setStatus(const QString& status) {
    status_label_->setText(status);
}

void BoardWindow::onDisconnectClicked() {
    if (is_streaming_) {
        appendLog("Отключение от доски...");
        grpc_client_->stopSubscribe();
        is_streaming_ = false;
    }
    close();
}
