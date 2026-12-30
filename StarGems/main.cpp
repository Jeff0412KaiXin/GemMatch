#include "ui/GameWindow.h"
#include "mock/MockGame.h"
#include <QApplication>
#include <QScreen>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const auto args = app.arguments();
    // 联调时只需将 normal 替换为实现 gems::Game 的团队后端。
    auto normal = std::make_unique<gems::MockGame>();
    gems::GameWindow window(std::move(normal), args.contains("--demo"), args.contains("--mute"));
    QSize size = QGuiApplication::primaryScreen()->availableGeometry().size() - QSize(32, 68);
    window.resize(QSize(1200, 800).scaled(size.boundedTo({1200, 800}), Qt::KeepAspectRatio));
    window.show();
    return app.exec();
}
