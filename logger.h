#ifndef LOGGER_H
#define LOGGER_H
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QTextStream>
#include <QMutex>
#include <QMutexLocker>
#include <QCoreApplication>
#include <QDebug>

#include <QDate>
#include <QMessageLogContext>
#include <QString>
#include <QByteArray>
#include <cstdio>

class Logger
{
public:
    // 初始化日志系统
    static void init();
};
#endif // LOGGER_H
