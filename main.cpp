#include "widget.h"
#include "logger.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    Logger::init();
    Widget w;
    w.show();
    return QApplication::exec();
}
