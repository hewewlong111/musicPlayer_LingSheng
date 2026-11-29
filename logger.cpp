#include "Logger.h"

#if defined(Q_OS_WIN) && defined(Q_CC_MSVC)
#include <qt_windows.h>
#endif

static QMutex logMutex;
// 获取程序所在目录
static QString logDir;
// 日志处理函数
void messageHandler(QtMsgType type,
                    const QMessageLogContext &context,
                    const QString &message)
{
    // 防止多个线程同时写入日志文件
    QMutexLocker locker(&logMutex);

    // 设置日志格式
    QString logText = qFormatLogMessage(type, context, message);

    //  输出到控制台
    QByteArray bytes = logText.toLocal8Bit();

    fprintf(stderr, "%s\n", bytes.constData());
    fflush(stderr);

#if defined(Q_OS_WIN) && defined(Q_CC_MSVC)
    if (IsDebuggerPresent())
    {
        const auto debugLine = (logText + u'\n').toStdWString();
        OutputDebugStringW(debugLine.c_str());
    }
#endif

    if (!QDir().mkpath(logDir))
    {
        fprintf(stderr, "Failed to create log directory\n");
    }

    // 按日期创建日志文件
    QString fileName = logDir + "/"
                       + QDate::currentDate().toString("yyyy-MM-dd")
                       + ".log";

    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly |
                   QIODevice::Append |
                   QIODevice::Text))
    {
        return;
    }


    QTextStream out(&file);
    out << logText << Qt::endl;
}

// 初始化日志系统
void Logger::init()
{
    logDir = QCoreApplication::applicationDirPath()
    + "/logs";
    // 设置日志格式
    qSetMessagePattern(
        "[%{time yyyy-MM-dd hh:mm:ss.zzz}] "
        "[%{type}] "
        "[Thread:%{threadid}] "
        "[%{file}:%{line}] "
        "[%{function}] "
        "%{message}"
        );

    // 注册日志处理函数
    qInstallMessageHandler(messageHandler);

    qDebug()<<logDir;
}