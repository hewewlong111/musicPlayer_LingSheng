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
// Signed play-URL gateway. The old wwwapi play/getdata endpoint returns
// err_code 30020 with no play_url, so it can no longer be used for playback.
static QString kugouPlayApi = "https://gateway.kugou.com/v5/url?";
// Device identifier obtained from Kugou's device-registration flow.
// If playback starts returning "本次请求需要验证"/errcode 20028 or "illegal key",
// this pair must be refreshed by registering a new device.
static QString kugouPlayDfid = "4EoMy51As5yk3SVOhD49HRie";
static QString kugouPlayMid = "284518501196851872963620994190374726487";
// Signed lyrics endpoints. fmt=lrc returns plain LRC text after Base64 decoding.
static QString kugouLyricSearchApi = "https://lyrics.kugou.com/v1/search?";
static QString kugouLyricDownloadApi = "https://lyrics.kugou.com/download?";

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

    //slot function for reporting media playback failures
    void handlePlayerError(QMediaPlayer::Error error, const QString &errorString);

    //slot function for displaying lyrics
    void lyricTextShow(QString);

    //play music
    void playSearchMusic();//double-click on a search result to play the music.
    void playHistoryMusic();//double-click the history playlist to play the music.


protected:
    //download and play the music songs
    void downloadPlayer(QString album_id,QString hash);

    //build the signed /v5/url request for a song
    QString buildPlayUrlRequest(const QString &hash, int albumId);

    //download and display lyrics using the song hash
    void downloadLyric(const QString &hash);

    //build signed lyric search/download requests
    QString buildLyricSearchRequest(const QString &hash) const;
    QString buildLyricDownloadRequest(const QString &id, const QString &accesskey) const;

    //access Http webpage; routerHeader is set for signed play requests
    void httpAccess(QString, const QByteArray &routerHeader = QByteArray());

    //prasing the music hash and album_id values using JSON
    void hashJsonAnalysis(QByteArray);

    //parse the signed play API JSON and extract the playable URL
    QString musicJsonAnalysis(QByteArray);

    //parse the lyric download JSON and return the decoded LRC text
    QString lyricJsonAnalysis(const QByteArray &jsonData) const;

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
