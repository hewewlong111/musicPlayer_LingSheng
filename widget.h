#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QPainter>//implement window redrawimg

#include <QNetworkRequest> //HTTP URL request management
#include <QNetworkAccessManager> //URL upload management
#include <QNetworkReply> //read the data returned by the server
#include <QEventLoop> //provide a way to enter and leave the event loop
#include <QJsonArray> //used to encapsulate Json arrays
#include <QJsonObject>//used to encapsulate Json objects
#include <QJsonDocument>

#include <QMediaPlayer>
#include <QDebug>


#include <QSqlDatabase> //connect to the database
#include <QSqlQuery> //execute SQL statements
#include <QSqlError> //retrieve database error information
#include <QSqlRecord>

#include <QMessageBox>
#include <QTime>
#include <qmath.h>
#include <QMouseEvent>

#include <QAudioOutput>

//static QString kugouSearchApi = "http://mobilecdn.kugou.com/api/v3/search/song?";
static QString kugouSearchApi = "https://songsearch.kugou.com/song_search_v2?";
static QString kugouDownloadApi = "https://wwwapi.kugou.com/yy/index.php?";

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

    void paintEvent(QPaintEvent* event) override;//processing window ui images

signals:
    void finish(QByteArray);
    void lyricShow(QString);

private slots:
    void on_pushButton_close_clicked();

    void on_pushButton_skin_clicked();

    void on_pushButton_about_clicked();

    void on_pushButton_search_clicked();

    void on_pushButton_previousTrack_clicked();

    void on_pushButton_playPause_clicked();

    void on_pushButton_nextTrack_clicked();

    void on_pushButton_loop_clicked();

    void on_ProgressSlider_valueChanged(int value);

    void on_ProgressSlider_sliderPressed();

    void on_ProgressSlider_sliderReleased();

    void on_volumeSlider_valueChanged(int value);

    //update the playback progress and diaplsyed time
    void updateDuration(qint64);

    //slot function for reading network data
    void netReply(QNetworkReply *);

    //slot function for displaying lyrics
    void lyricTextShow(QString);

    //play music
    void playSearchMusic();//double-click on a search result to play the music.
    void playHistoryMusic();//double-click the history playlist to play the music.


protected:
    //download and play the music songs
    void downloadPlayer(QString album_id,QString hash);

    //access Http webpage
    void httpAccess(QString);

    //prasing the music hash and album_id values using JSON
    void hashJsonAnalysis(QByteArray);

    //search for music data information in JSON format and
    //parse it to extract the actual music files and lyrics.
    QString musicJsonAnalysis(QByteArray);

private:
    Ui::Widget *ui;

    //network player SQLite database
    QNetworkRequest *request;
    QNetworkAccessManager *manager;
    QMediaPlayer *player;
    QStringList *playerlist;
    QSqlDatabase db;
    int num,row;

    //handle mouse drag operations for window movement
    QPoint m_mousePoint;
    QPoint movePoint;
    bool mousePress;

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
};
#endif // WIDGET_H
