#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <QWidget>

extern "C" int poker_qt_probe_run() {
    int argc = 1;
    char app_name[] = "poker-offline-rust";
    char* argv[] = { app_name, nullptr };
    QApplication app(argc, argv);

    QMainWindow window;
    auto* label = new QLabel(QStringLiteral("Qt Widgets bridge: Rust host"), &window);
    label->setAlignment(Qt::AlignCenter);
    window.setCentralWidget(label);
    window.resize(640, 360);
    window.setWindowTitle(QStringLiteral("Poker Offline — Qt bridge probe"));
    window.show();
    return app.exec();
}
