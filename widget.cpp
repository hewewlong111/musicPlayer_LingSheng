#include "widget.h"
#include "ui_widget.h"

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
    if(reply->error() == QNetworkReply::NoError){
        QByteArray data=reply->readAll();
        emit finish(data);
    }else{
        qDebug()<<reply->errorString();
    }

    reply->deleteLater();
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
    }

    sql=QString("select hash from searchlist where hash = '%1'").arg(hash);
    if(!query.exec(sql)){
        QMessageBox::critical(nullptr,QObject::tr("select hash error."),db.lastError().text());
    }
    if(query.next()==NULL){
        sql=QString("insert into historysong values(NULL,'%1','%2','%3','%4')").arg(songname).arg(singername).arg(album_id).arg(hash);
        if(!query.exec(sql)){
            QMessageBox::critical(nullptr,QObject::tr("insert historysong error."),db.lastError().text());
        }
    }

}

void Widget::playHistoryMusic()
{

}

void Widget::downloadPlayer(QString album_id, QString hash)
{
    QString url=kugouDownloadApi+QString("r=play/getdata"
                                             "&hash=%1&album_id=%2"
                                             "&dfid=lspkkkh3QKS9P0iJupz0oTy5G"
                                             "&mid=de94e92794f31e9cd6ff4cb309d2baa2"
                                             "&platid=4").arg(hash).arg(album_id);
    httpAccess(url);

    QByteArray JsonData;
    QEventLoop loop;
    auto d=connect(this,&Widget::finish,[&](const QByteArray &data){
        JsonData=data;
        loop.exit(1);
    });
    loop.exec();
    disconnect(d);

    //parse the music to be played
    QString music=musicJsonAnalysis(JsonData);
    player->setSource(QUrl(music));

    //set volume
    QAudioOutput *audioOutput = new QAudioOutput(this);
    player->setAudioOutput(audioOutput);
    audioOutput->setVolume(1);

    //set the volume slider
    ui->volumeSlider->setValue(100);

    //play music
    player->play();
}

void Widget::httpAccess(QString url)
{
    //instantiating network request operations
    request=new QNetworkRequest;

    //store the URL web address in the request
    request->setUrl(url);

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
                    if(album.contains("AlbumName")){
                        album_id=album.value("AlbumName").toString();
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
        }
    }

    if(document.isArray()){
        qDebug()<<"Array";
    }
}

QString Widget::musicJsonAnalysis(QByteArray JsonData)
{
    QJsonDocument document=QJsonDocument::fromJson(JsonData);
    if(document.isObject()){
        QJsonObject data=document.object();
        if(data.contains("data")){
            QJsonObject objectPlayUrl=data.value("data").toObject();
            if(objectPlayUrl.contains("lyrics")){
                emit lyricShow(objectPlayUrl.value("lyrics").toString());
            }
            if(objectPlayUrl.contains("play_url")){
                return objectPlayUrl.value("play_url").toString();
            }
        }
        if(document.isArray()){
            qDebug()<<"Array.";
        }
    }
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

