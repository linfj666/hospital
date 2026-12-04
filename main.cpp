#include "mainwindow.h"
#include "database.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("hospital"));

    // 数据库打不开就明确提示并退出，而不是带着空数据硬跑
    if (!Database::instance().open()) {
        QMessageBox::critical(nullptr, QStringLiteral("启动失败"),
                              QStringLiteral("无法打开数据库：\n%1")
                                  .arg(Database::instance().lastError()));
        return 1;
    }

    MainWindow w;
    w.show();
    return QApplication::exec();
}
