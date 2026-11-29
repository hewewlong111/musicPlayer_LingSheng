#include "widget.h"
#include "ui_widget.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QMap>
#include <QTimer>

namespace {

QString md5Hex(const QByteArray &data)
{
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Md5).toHex());
}

QString buildSignedLyricQuery(const QMap<QString, QString> &params)
{
    const QString signSalt = QStringLiteral("OIlwieks28dk2k092lksi2UIkp");

    QString sorted;
    const QStringList keys = params.keys();
    for (const QString &key : keys) {
        sorted += key + QLatin1Char('=') + params.value(key);
    }

    QMap<QString, QString> finalParams = params;
    finalParams.insert(QStringLiteral("signature"),
                       md5Hex((signSalt + sorted + signSalt).toUtf8()));

    QString query;
    const QStringList finalKeys = finalParams.keys();
    for (int i = 0; i < finalKeys.size(); ++i) {
        if (i) {
            query += QLatin1Char('&');
        }
        query += QString::fromLatin1(QUrl::toPercentEncoding(finalKeys.at(i))) + QLatin1Char('=')
                 + QString::fromLatin1(QUrl::toPercentEncoding(finalParams.value(finalKeys.at(i))));
    }

    return query;
}

} // namespace

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    //prevent window size changes
    this->setFixedSize(this->geometry().size());

    //remove the title bar
    this->setWindowFlag(Qt::FramelessWindowHint);

    //1.check if a database connection exists.if it dose,obtain the connection.
    //if it doesn't,establish a new connection.
    if(QSqlDatabase::contains("sql_default_connection")){
        //get the link based on the database's default connection name
        db=QSqlDatabase::database("sql_default_connection");
    }else{
        db=QSqlDatabase::addDatabase("QSQLITE");//add a database to obtain its default connection
        db.setDatabaseName("mp3listDatabase.db");//set the database file name
    }

    //2.open the database and open the identifier (QSqlQuery class)
    if(!db.open()){
        QMessageBox::critical(nullptr,QObject::tr("Open Data Error."),db.lastError().text());
    }else{
        //3.define the query object to obtain the identifier of the opened database
        QSqlQuery query;
        QString sql=
            "create table if not exists searchlist("
            "id integer,"
            "songname text,"
            "singername text,"
            "album_id text,"
            "hash text)";

        if(!query.exec(sql)){
            QMessageBox::critical(nullptr,QObject::tr("create searchlist error."),db.lastError().text());
        }

        //song trace data table
        sql=
            "create table if not exists historysong("
            "id integer primary key autoincrement,"
            "songname text,"
            "singername text,"
            "album_id text,"
            "hash text)";

        if(!query.exec(sql)){
            QMessageBox::critical(nullptr,QObject::tr("create historysong error."),db.lastError().text());
        }

        //query the inserted song data in the historical data table
        sql="select *from historysong";
        if(!query.exec(sql)){
            QMessageBox::critical(nullptr,QObject::tr("search historysong error."),db.lastError().text());
        }

        while(query.next()){
            QString songname,singername;
            QSqlRecord rec=query.record();
            int songnameIndex=rec.indexOf("songname");
            int singernameIndex=rec.indexOf("singername");

            if(songnameIndex!=-1&&singernameIndex!=-1){
                songname=query.value(songnameIndex).toString();
                singername=query.value(singernameIndex).toString();
            }

            QString strshow=songname + "--" + singername;
            QListWidgetItem *item = new QListWidgetItem(strshow);
            ui->listWidget_History->addItem(item);
        }
    }

    //playback operations
    player=new QMediaPlayer;
    playerlist=new QStringList;
    /*connect(player,
            SIGNAL(positionChanged(qint64)),
            this,
            SLOT(updateDuration(qint64)));*/
    connect(player,&QMediaPlayer::positionChanged,this,&Widget::updateDuration);
    connect(player,&QMediaPlayer::errorOccurred,this,&Widget::handlePlayerError);
    /*connect(this,
            SIGNAL(lyricShow(QString)),
            this,
            SLOT(lyricTextShow(QString)));*/
    connect(this,&Widget::lyricShow,this,&Widget::lyricTextShow);

    /*connect(ui->listWidget_search1,
            SIGNAL(doubleClicked(QModelIndex)),
            this,
            SLOT(playSearchMusic()));*/
    connect(ui->listWidget_search1,&QListWidget::doubleClicked,this,&Widget::playSearchMusic);
    connect(ui->listWidget_History,&QListWidget::doubleClicked,this,&Widget::playHistoryMusic);

    num=0;
}

Widget::~Widget()
{
    delete ui;
}

void Widget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.drawPixmap(0,0,width(),height(),QPixmap(":/new/prefix1/Images/musicplayer_ui.jpg"));
}

void Widget::on_pushButton_close_clicked()
{

    //关闭窗口
    close();
}


void Widget::on_pushButton_skin_clicked()
{

}


void Widget::on_pushButton_about_clicked()
{

}

//search for music
void Widget::on_pushButton_search_clicked()
{
    //clear the existing song data
    ui->listWidget_search1->clear();

    //first,clean up the data already stored in the database,such as hash values.
    QSqlQuery query;
    QString sql="delete from searchlist;";
    if(!query.exec(sql)){
        QMessageBox::critical(nullptr,QObject::tr("delete searchlist error."),db.lastError().text());
    }

    //based on the MP3 music name entered by the user,initiate a request.
    QString url=kugouSearchApi+QString("format=json&keyword=%1&page=1&pagesize=20&showtype=1").arg(ui->lineEdit_Search->text());
    httpAccess(url);

    QByteArray JsonData;
    QEventLoop loop;
    auto c=connect(this,&Widget::finish,[&](const QByteArray &data){
        JsonData = data;
        loop.exit(1);
    });
    loop.exec();
    disconnect(c);

    //parse the data from the webpage response,and store the music hash and album_ID obtained
    //from the search,along with the list index value,in the database.
    hashJsonAnalysis(JsonData);
}

void Widget::on_pushButton_previousTrack_clicked()
{

}


void Widget::on_pushButton_playPause_clicked()
{

}


void Widget::on_pushButton_nextTrack_clicked()
{

}


void Widget::on_pushButton_loop_clicked()
{

}


void Widget::on_ProgressSlider_valueChanged(int value)
{

}


void Widget::on_ProgressSlider_sliderPressed()
{

}


void Widget::on_ProgressSlider_sliderReleased()
{

}


void Widget::on_volumeSlider_valueChanged(int value)
{

}

void Widget::updateDuration(qint64 value)
{
    ui->ProgressSlider->setRange(0,player->duration());
    ui->ProgressSlider->setValue(value);
}

void Widget::netReply(QNetworkReply *reply)
{
    //retrieve the response information,a status code of 200 indicates success.
    QVariant status_code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    qDebug()<<"Widget::netReply::"<<status_code;

    reply->attribute(QNetworkRequest::RedirectionTargetAttribute);

    //return if there are no errors
    if(reply->error() != QNetworkReply::NoError){
        qWarning() << "Widget::netReply::network error"
                   << static_cast<int>(reply->error()) << reply->errorString();
        // Wake up any local QEventLoop waiting for finish() instead of hanging forever.
        emit finish(QByteArray());
    }else{
        const int httpStatus = status_code.isValid() ? status_code.toInt() : -1;
        if(httpStatus >= 400){
            qWarning() << "Widget::netReply::http error" << httpStatus;
            emit finish(QByteArray());
        }else{
            QByteArray data=reply->readAll();
            //qDebug().noquote() <<"data"<< QString::fromUtf8(data);
            emit finish(data);
        }
    }

    reply->deleteLater();
}

void Widget::handlePlayerError(QMediaPlayer::Error error, const QString &errorString)
{
    // Do not log the full source URL: play URLs may contain temporary tokens.
    const QString safeError = errorString.section(QLatin1Char('?'), 0, 0);
    qCritical() << "Widget::handlePlayerError::error" << static_cast<int>(error) << safeError;

    QMessageBox::warning(this,
                         QObject::tr("Playback Error."),
                         QObject::tr("Media playback failed: %1").arg(safeError));
}

void Widget::lyricTextShow(QString lycris)
{
    ui->textBrowser_Lyric->setFont(QFont("宋体",10,QFont::Bold));
    ui->textBrowser_Lyric->setTextColor(Qt::white);
    ui->textBrowser_Lyric->setText(lycris);
}

void Widget::playSearchMusic()
{
    //obtain the index corresponding to the double-clicked song,which is the ID number
    //of the data table in the database.
    int row=ui->listWidget_search1->currentRow();
    qDebug()<<"row-->"<<row;

    //query the music data information stored in the data table of the search database
    QSqlQuery query;
    QString sql=QString("select *from searchlist where id=%1;").arg(row);
    if(!query.exec(sql)){
        QMessageBox::critical(nullptr,QObject::tr("select searchlist table error."),db.lastError().text());
    }

    //store the data information of the selected music in the history data table
    QString songname,singername,album_id,hash;
    while(query.next()){
        QSqlRecord recd=query.record();
        int songkey=recd.indexOf("songname");
        int singerkey=recd.indexOf("singername");
        int albumkey=recd.indexOf("album_id");
        int hashkey=recd.indexOf("hash");

        songname=query.value(songkey).toString();
        singername=query.value(singerkey).toString();
        album_id=query.value(albumkey).toString();
        hash=query.value(hashkey).toString();
        qDebug()<<"songname:"<<songname<<",singername:"<<singername<<",album_id:"<<album_id;
    }

    sql=QString("select hash from historysong where hash = '%1'").arg(hash);
    if(!query.exec(sql)){
        QMessageBox::critical(nullptr,QObject::tr("select hash error."),db.lastError().text());
    }
    if(!query.next()){
        sql=QString("insert into historysong values(NULL,'%1','%2','%3','%4')").arg(songname).arg(singername).arg(album_id).arg(hash);
        if(!query.exec(sql)){
            QMessageBox::critical(nullptr,QObject::tr("insert historysong error."),db.lastError().text());
        }
        //save the parsed music name to the list widget_history
        QString show=songname+"--"+singername;
        qDebug()<<"show:"<<show;
        QListWidgetItem *item=new QListWidgetItem(show);
        ui->listWidget_History->addItem(item);
    }
    downloadPlayer(album_id,hash);
}

void Widget::playHistoryMusic()
{

}

QString Widget::buildPlayUrlRequest(const QString &hash, int albumId)
{
    // The /v5/url gateway signs a sorted "key=value" list with MD5.
    // A registered dfid/mid pair is required; a made-up dfid is rejected with
    // errcode 20028 ("本次请求需要验证").
    const QString loweredHash = hash.trimmed().toLower();
    const qint64 clienttime = QDateTime::currentSecsSinceEpoch();
    const QString signSalt = QStringLiteral("OIlwieks28dk2k092lksi2UIkp");
    const QString keySalt = QStringLiteral("57ae12eb6890223e355ccfcb74edf70d");

    QMap<QString, QString> params;
    params.insert(QStringLiteral("album_id"), QString::number(albumId));
    params.insert(QStringLiteral("area_code"), QStringLiteral("1"));
    params.insert(QStringLiteral("hash"), loweredHash);
    params.insert(QStringLiteral("ssa_flag"), QStringLiteral("is_fromtrack"));
    params.insert(QStringLiteral("version"), QStringLiteral("11430"));
    params.insert(QStringLiteral("page_id"), QStringLiteral("151369488"));
    params.insert(QStringLiteral("quality"), QStringLiteral("128"));
    params.insert(QStringLiteral("album_audio_id"), QStringLiteral("0"));
    params.insert(QStringLiteral("behavior"), QStringLiteral("play"));
    params.insert(QStringLiteral("pid"), QStringLiteral("2"));
    params.insert(QStringLiteral("cmd"), QStringLiteral("26"));
    params.insert(QStringLiteral("pidversion"), QStringLiteral("3001"));
    params.insert(QStringLiteral("IsFreePart"), QStringLiteral("0"));
    params.insert(QStringLiteral("ppage_id"), QStringLiteral("463467626,350369493,788954147"));
    params.insert(QStringLiteral("cdnBackup"), QStringLiteral("1"));
    params.insert(QStringLiteral("module"), QString());
    params.insert(QStringLiteral("clientver"), QStringLiteral("11430"));
    params.insert(QStringLiteral("dfid"), kugouPlayDfid);
    params.insert(QStringLiteral("mid"), kugouPlayMid);
    params.insert(QStringLiteral("uuid"), QStringLiteral("-"));
    params.insert(QStringLiteral("appid"), QStringLiteral("1005"));
    params.insert(QStringLiteral("clienttime"), QString::number(clienttime));
    params.insert(QStringLiteral("key"),
                  md5Hex((loweredHash + keySalt + QStringLiteral("1005")
                          + kugouPlayMid + QStringLiteral("0")).toUtf8()));

    QString sorted;
    const QStringList sortedKeys = params.keys();
    for (const QString &key : sortedKeys) {
        sorted += key + QLatin1Char('=') + params.value(key);
    }
    params.insert(QStringLiteral("signature"),
                  md5Hex((signSalt + sorted + signSalt).toUtf8()));

    // Build the query manually: QUrlQuery omits the '=' for empty values
    // (module=) and the signature is computed over the raw query string.
    QString query;
    const QStringList keys = params.keys();
    for (int i = 0; i < keys.size(); ++i) {
        if (i) {
            query += QLatin1Char('&');
        }
        query += QString::fromLatin1(QUrl::toPercentEncoding(keys.at(i))) + QLatin1Char('=')
                 + QString::fromLatin1(QUrl::toPercentEncoding(params.value(keys.at(i))));
    }
    return kugouPlayApi + query;
}

QString Widget::buildLyricSearchRequest(const QString &hash) const
{
    QMap<QString, QString> params;
    params.insert(QStringLiteral("album_audio_id"), QStringLiteral("0"));
    params.insert(QStringLiteral("appid"), QStringLiteral("1005"));
    params.insert(QStringLiteral("clientver"), QStringLiteral("20489"));
    params.insert(QStringLiteral("duration"), QStringLiteral("0"));
    params.insert(QStringLiteral("hash"), hash.trimmed().toLower());
    params.insert(QStringLiteral("keyword"), QString());
    params.insert(QStringLiteral("lrctxt"), QStringLiteral("1"));
    params.insert(QStringLiteral("man"), QStringLiteral("no"));
    params.insert(QStringLiteral("dfid"), kugouPlayDfid);
    params.insert(QStringLiteral("mid"), kugouPlayMid);
    params.insert(QStringLiteral("uuid"), QStringLiteral("-"));
    params.insert(QStringLiteral("clienttime"),
                  QString::number(QDateTime::currentSecsSinceEpoch()));

    return kugouLyricSearchApi + buildSignedLyricQuery(params);
}

QString Widget::buildLyricDownloadRequest(const QString &id,
                                          const QString &accesskey) const
{
    QMap<QString, QString> params;
    params.insert(QStringLiteral("ver"), QStringLiteral("1"));
    params.insert(QStringLiteral("client"), QStringLiteral("android"));
    params.insert(QStringLiteral("id"), id);
    params.insert(QStringLiteral("accesskey"), accesskey);
    params.insert(QStringLiteral("fmt"), QStringLiteral("lrc"));
    params.insert(QStringLiteral("charset"), QStringLiteral("utf8"));
    params.insert(QStringLiteral("appid"), QStringLiteral("1005"));
    params.insert(QStringLiteral("clientver"), QStringLiteral("20489"));
    params.insert(QStringLiteral("dfid"), kugouPlayDfid);
    params.insert(QStringLiteral("mid"), kugouPlayMid);
    params.insert(QStringLiteral("uuid"), QStringLiteral("-"));
    params.insert(QStringLiteral("clienttime"),
                  QString::number(QDateTime::currentSecsSinceEpoch()));

    return kugouLyricDownloadApi + buildSignedLyricQuery(params);
}

QString Widget::lyricJsonAnalysis(const QByteArray &jsonData) const
{
    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        qWarning() << "Widget::lyricJsonAnalysis::invalid lyric JSON"
                   << parseError.errorString();
        return QString();
    }

    const QJsonObject result = document.object();
    const int status = result.value("status").toInt(-1);
    const int errorCode = result.value("error_code").toInt(-1);

    if (status != 200 || errorCode != 0) {
        qWarning() << "Widget::lyricJsonAnalysis::lyric API rejected request"
                   << "status" << status
                   << "error_code" << errorCode;
        return QString();
    }

    const QString content = result.value("content").toString();
    if (content.isEmpty()) {
        qWarning() << "Widget::lyricJsonAnalysis::empty lyric content";
        return QString();
    }

    const QByteArray lrcBytes = QByteArray::fromBase64(content.toLatin1());
    const QString lrcText = QString::fromUtf8(lrcBytes);

    if (lrcText.trimmed().isEmpty()) {
        qWarning() << "Widget::lyricJsonAnalysis::decoded lyric is empty";
        return QString();
    }

    return lrcText;
}

void Widget::downloadLyric(const QString &hash)
{
    auto waitReply = [this]() -> QByteArray {
        QByteArray data;
        QEventLoop loop;
        QTimer timeout;

        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

        auto connection = connect(this, &Widget::finish, this,
                                  [&](const QByteArray &replyData) {
            data = replyData;
            loop.quit();
        });

        timeout.start(15000);
        loop.exec();
        disconnect(connection);

        return data;
    };

    // 1. Search for a lyric candidate using the same song hash as playback.
    httpAccess(buildLyricSearchRequest(hash));
    const QByteArray searchData = waitReply();
    QJsonParseError searchError;
    QJsonDocument searchDoc = QJsonDocument::fromJson(searchData, &searchError);

    if (searchError.error != QJsonParseError::NoError || !searchDoc.isObject()) {
        qWarning() << "Widget::downloadLyric::invalid lyric search response"
                   << searchError.errorString();
        emit lyricShow(QStringLiteral("歌词请求失败"));
        return;
    }

    const QJsonObject searchResult = searchDoc.object();
    const int searchStatus = searchResult.value("status").toInt(-1);
    const int searchErrcode = searchResult.value("errcode").toInt(-1);

    if (searchStatus != 200 || searchErrcode != 200) {
        qWarning() << "Widget::downloadLyric::lyric search failed"
                   << "status" << searchStatus
                   << "errcode" << searchErrcode;
        emit lyricShow(QStringLiteral("歌词请求失败"));
        return;
    }

    const QJsonArray candidates = searchResult.value("candidates").toArray();
    if (candidates.isEmpty()) {
        qDebug() << "Widget::downloadLyric::no lyric candidate";
        emit lyricShow(QStringLiteral("暂无歌词"));
        return;
    }

    const QJsonObject candidate = candidates.at(0).toObject();
    const QString id = candidate.value("id").toString();
    const QString accesskey = candidate.value("accesskey").toString();

    if (id.isEmpty() || accesskey.isEmpty()) {
        qWarning() << "Widget::downloadLyric::missing lyric id or accesskey";
        emit lyricShow(QStringLiteral("暂无歌词"));
        return;
    }

    // 2. Download the LRC text. fmt=lrc avoids the encrypted KRC format.
    httpAccess(buildLyricDownloadRequest(id, accesskey));
    const QByteArray downloadData = waitReply();

    const QString lrcText = lyricJsonAnalysis(downloadData);
    if (lrcText.isEmpty()) {
        emit lyricShow(QStringLiteral("暂无歌词"));
        return;
    }

    qDebug() << "Widget::downloadLyric::lyric downloaded"
             << "chars" << lrcText.size();
    emit lyricShow(lrcText);
}

void Widget::downloadPlayer(QString album_id, QString hash)
{
    qDebug() << "album_id:" << album_id << "hash" << hash;

    // The play gateway needs x-router (a plain request returns HTTP 502).
    httpAccess(buildPlayUrlRequest(hash, album_id.toInt()), "trackercdn.kugou.com");

    QByteArray JsonData;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    auto d=connect(this,&Widget::finish,[&](const QByteArray &data){
        JsonData=data;
        loop.quit();
    });
    timeout.start(15000);
    loop.exec();
    disconnect(d);

    qDebug().noquote() << "JsonData:\n"
                       << QString::fromUtf8(QJsonDocument::fromJson(JsonData).toJson(QJsonDocument::Indented));

    // The new endpoint has no lyrics; clear the pane so the previous song's
    // lyrics are not left behind.
    emit lyricShow(QString());

    //parse the music to be played
    QString music=musicJsonAnalysis(JsonData);
    qDebug()<<"musicJson:"<<music;
    if(music.isEmpty()){
        qWarning() << "Widget::downloadPlayer::no playable URL, skip setSource/play";
        QMessageBox::warning(this,
                             QObject::tr("Cannot Play."),
                             QObject::tr("The music service did not return a playable URL. The device authorization may have expired. Please try another song."));
        return;
    }

    player->setSource(QUrl(music));

    //set volume
    QAudioOutput *audioOutput = new QAudioOutput(this);
    player->setAudioOutput(audioOutput);
    audioOutput->setVolume(1);

    //set the volume slider
    ui->volumeSlider->setValue(100);

    //play music
    player->play();

    // Download and display lyrics after the play request has finished.
    // Requests must be sequential because finish(QByteArray) has no request id.
    downloadLyric(hash);
}

void Widget::httpAccess(QString url, const QByteArray &routerHeader)
{
    //instantiating network request operations
    request=new QNetworkRequest;

    //store the URL web address in the request
    request->setUrl(url);

    //the signed play gateway needs an Android User-Agent and x-router header
    if(!routerHeader.isEmpty()){
        request->setRawHeader("User-Agent",
                              "Android15-1070-11083-46-0-DiscoveryDRADProtocol-wifi");
        request->setRawHeader("x-router", routerHeader);
    }

    //instantiated network management(access)
    manager=new QNetworkAccessManager;

    //use the GET method to upload the specific request
    manager->get(*request);

    //when the webpage receives a response,the "finished" signal is triggred,
    //allowing us to read the data information;
    /*connect(manager,
            SIGNAL(finished(QNetworkReply*)),
            this,
            SLOT(netReply(QNetworkReply*)));*/
    connect(manager,
            &QNetworkAccessManager::finished,
            this,
            &Widget::netReply);
}

void Widget::hashJsonAnalysis(QByteArray JsonData)
{
    QJsonDocument document=QJsonDocument::fromJson(JsonData);
    if(document.isObject()){
        QJsonObject data=document.object();

        if(data.contains("data")){
            QJsonObject objectInfo=data.value("data").toObject();
            if(objectInfo.contains("lists")){
                QJsonArray objectHash=objectInfo.value("lists").toArray();

                for(int i=0;i<objectHash.count();i++){
                    QString songname,singername,album_id,hash;
                    QJsonObject album=objectHash.at(i).toObject();
                    if(album.contains("AlbumID")){
                        album_id=album.value("AlbumID").toString();
                        qDebug()<<"album_id::"<<album_id;
                    }
                    if(album.contains("SingerName")){
                        singername=album.value("SingerName").toString();
                    }
                    if(album.contains("SongName")){
                        songname=album.value("SongName").toString();
                    }
                    if(album.contains("FileHash")){
                        hash=album.value("FileHash").toString();
                    }

                    QSqlQuery query;
                    QString sql=QString("insert into searchlist values(%1,'%2','%3','%4','%5')").arg(QString::number(i)).arg(songname).arg(singername).arg(album_id).arg(hash);
                    if(!query.exec(sql)){
                        QMessageBox::critical(nullptr,QObject::tr("insert searchlist Error."),db.lastError().text());
                    }

                    //store the parsed music names in the listwidget_search1 control list for display
                    QString show=songname+"--"+singername;
                    QListWidgetItem *item=new QListWidgetItem(show);
                    ui->listWidget_search1->addItem(item);
                }
            }
        }else{
            qDebug()<<"不包含data";
        }
    }

    if(document.isArray()){
        qDebug()<<"Array";
    }
}

QString Widget::musicJsonAnalysis(QByteArray JsonData)
{
    QJsonParseError parseError;
    QJsonDocument document=QJsonDocument::fromJson(JsonData,&parseError);
    if(parseError.error != QJsonParseError::NoError){
        qWarning() << "Widget::musicJsonAnalysis::invalid JSON"
                   << parseError.errorString();
        return QString();
    }
    if(!document.isObject()){
        qWarning() << "Widget::musicJsonAnalysis::unexpected JSON root type";
        return QString();
    }

    // /v5/url answers HTTP 200 even when it refuses the request. status must be 1.
    const QJsonObject result=document.object();
    const int status=result.value("status").toInt(-1);
    if(status != 1){
        qWarning() << "Widget::musicJsonAnalysis::play API rejected request"
                   << "status" << status
                   << "errcode" << result.value("errcode").toString()
                   << "error" << result.value("error").toString();
        return QString();
    }

    // Prefer the primary CDN list, fall back to the backup list.
    const QJsonArray primaryUrls=result.value("url").toArray();
    const QJsonArray backupUrls=result.value("backupUrl").toArray();
    for (const QJsonArray &urls : {primaryUrls, backupUrls}) {
        for (const QJsonValue &value : urls) {
            if(value.isString() && !value.toString().trimmed().isEmpty()){
                return value.toString().trimmed();
            }
        }
    }

    qWarning() << "Widget::musicJsonAnalysis::missing or empty play URL";
    return QString();
}

void Widget::mouseMoveEvent(QMouseEvent *event)
{
    if(mousePress){
        QPoint movepos=event->globalPosition().toPoint();
        move(movepos - movePoint);
    }
}

void Widget::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    mousePress = false;
}

void Widget::mousePressEvent(QMouseEvent *event)
{
    if(event->button()==Qt::LeftButton){
        mousePress = true;
        movePoint = event->globalPosition().toPoint()-pos();
    }
}

