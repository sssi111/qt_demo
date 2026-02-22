#include <QApplication>
#include "StartWindow.h"
#include "GrpcBoardClient.h"
#include <memory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    auto grpc_client = std::make_shared<GrpcBoardClient>();
    
    StartWindow window(grpc_client);
    window.show();
    
    return app.exec();
}
