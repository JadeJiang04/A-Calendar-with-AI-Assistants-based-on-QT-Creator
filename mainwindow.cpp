#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDateTime>
#include <QApplication>
#include <QTimer>
#include <QFileDialog>
#include <QTextEdit>
#include <QFile>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QAuthenticator>
#include "txt.h"
#include <picture.cpp>
#include "information.h"
#include "email.h"
#include "nocpr.cpp"
#include "mtest.cpp"
#include "convert.cpp"
#include "processed_announcement.cpp"
#include "first.cpp"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QTimer * qtimer;
    qtimer = new QTimer();
    qtimer->setInterval(1000);
    qtimer->start();
    connect(qtimer,SIGNAL(timeout()),this,SLOT(update_time()));
    Init();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::Init(){
    QString filePath = "/announcements.txt";
    deleteFiles(QDir::currentPath()+"/scheduleFile");

    QDateTime nowdatetime = QDateTime::currentDateTime();
    QDate nowdate = nowdatetime.date();

    ui->now_date->setDate(nowdatetime.date());

    ui->LineEdit_1->setEchoMode(QLineEdit::Password);
    ui->LineEdit_1->setStyleSheet("QLineEdit { password-character: 9679; }");

    int day = nowdate.day();
    QDate firstdayofmonth = nowdate.addDays(-day+1);
    int firstday_week = firstdayofmonth.dayOfWeek();
    for(int i=1;i<=7;i++){
        QPushButton*daybutton = this->findChild<QPushButton *>("Week_"+QString::number(i));
        daybutton->setStyleSheet("QPushButton{background:white;color:red;border:none;}");
    }
    update_calendar(nowdate,firstday_week);
}

void MainWindow::update_calendar(QDate nowdate,int firstday_week){
    nowdate = nowdate.addMonths(-1);
    for(int i=1;i<firstday_week;i++){
        QPushButton*daybutton = this->findChild<QPushButton *>("Date_"+QString::number(i));
        daybutton->setStyleSheet("QPushButton{background:white;color:grey;border:none;}");
        daybutton->setText(QString(" "));
    } 
    nowdate = nowdate.addMonths(1);
    int num_date=nowdate.daysInMonth();
    selectedDate = nowdate;
    QDate firstDayOfMonth = QDate(nowdate.year(), nowdate.month(), 1);
    for(int i=firstday_week;i<=42;i++){
        QPushButton*daybutton = this->findChild<QPushButton *>("Date_"+QString::number(i));
        if(i<num_date+firstday_week){
            daybutton->setText(QString::number(i-firstday_week+1));
            QString dayn=firstDayOfMonth.toString();
            QString filePath = QDir::currentPath()+"/scheduleFile/"+dayn+" Activities.json";

            QFile file(filePath);
            if(file.open(QIODevice::ReadOnly | QIODevice::Text))
                daybutton->setStyleSheet("QPushButton{background:yellow;color:black;border:none;}");
            else daybutton->setStyleSheet("QPushButton{background:white;color:black;border:none;}");
            connect(daybutton,SIGNAL(clicked()),this,SLOT(click_date()));
            firstDayOfMonth=firstDayOfMonth.addDays(1);
        }
        else if(i>num_date+firstday_week-1){
            daybutton->setStyleSheet("QPushButton{background:white;color:grey;border:none;}");
            daybutton->setText(QString(" "));
        }
        if(nowdate.year() == selectedDate.year()
        && nowdate.month() == selectedDate.month()
        && (i-firstday_week+1) == selectedDate.day())
            daybutton->setStyleSheet("QPushButton{background:rgb(220,220,220);color:black;border-radius:10px;}");
        // else daybutton->setStyleSheet("QPushButton{background:white;color:black;border:none;}");
    }

    QString fileName = selectedDate.toString();
    openFileInTextEdit(ui->textEdit,QString(QDir::currentPath()+"\\scheduleFile"));
}

void MainWindow::date_change(const QDate &changedDate){
    selectedDate=changedDate;
    int firstday_week = changedDate.addDays(-1*changedDate.day()+1).dayOfWeek();
    update_calendar(changedDate,firstday_week);
}

void MainWindow::update_time(){
    QDateTime nowdatetime = QDateTime::currentDateTime();
    QString str_nowdatetime = nowdatetime.date().toString("yyyy-MM-dd")+"  "+nowdatetime.time().toString("hh:mm:ss");
    ui->current_time->setText(str_nowdatetime);
}

void MainWindow::click_date(){
    for(int i=1;i<=42;i++){
        QPushButton *daybutton = this->findChild<QPushButton *>("Date_"+QString::number(i));
        daybutton->setStyleSheet("QPushButton{background:white;color:black;border:none;}");
    }
    QPushButton *daybutton = qobject_cast<QPushButton *>(sender());
    int selectedButtonDay = daybutton->text().toInt();
    selectedDate = selectedDate.addDays(selectedButtonDay - selectedDate.day());
    date_change(selectedDate);
    // if(daybutton->text()!=" "){
    //     daybutton->setStyleSheet("QPushButton{background:rgb(220,220,220);color:black;border-radius:10px;}");
    // }
    // ui->now_date->setDate(selectedDate);
    // openFileInTextEdit(ui->textEdit,QString(QDir::currentPath()+"\\scheduleFile"));
}

void MainWindow::on_now_date_dateChanged(const QDate &date){date_change(date);}

void MainWindow::on_left_month_clicked(){
    selectedDate=selectedDate.addMonths(-1);
    ui->now_date->setDate(selectedDate);
    date_change(selectedDate);
}

void MainWindow::on_right_month_clicked(){
    selectedDate=selectedDate.addMonths(1);
    ui->now_date->setDate(selectedDate);
    date_change(selectedDate);
}

void MainWindow::on_textEdit_textChanged(){
    QString runPth = QDir::currentPath()+"\\scheduleFile";
    QDir dir(runPth);
    if(!dir.exists())dir.mkdir(runPth);

    QString fileName=selectedDate.toString();
    QString filePath=(QString(QDir::currentPath()+"\\scheduleFile\\%1.json").arg(fileName));
    QFile file(filePath);

    QString content = ui->textEdit->toPlainText();
    QByteArray BA=content.toUtf8();

    if(QFile::exists(filePath))qDebug()<<"exists";
    else qDebug()<<"not exists";
    file.open(QIODevice::WriteOnly | QIODevice::Text);
    file.write(BA);
    file.close();
}

void MainWindow::openFileInTextEdit(QTextEdit *textEdit, const QString &filePosition){
    // QString runPth = QDir::currentPath()+"\\scheduleFile";
    // QDir dir(runPth);
    // if(!dir.exists())dir.mkdir(runPth);

    QString fileName1=selectedDate.toString();
    QString filePath1(QString(filePosition+"\\%1.json").arg(fileName1));
    QFile file1(filePath1);

    file1.open(QIODevice::ReadOnly | QIODevice::Text);
    QTextStream stream1(&file1);
    QString content1;
    content1=stream1.readAll();
    ui->textEdit->setPlainText(content1);
    file1.close();

    QString fileName2=selectedDate.toString()+" Activities";
    QString filePath2(QString(filePosition+"\\%1.json").arg(fileName2));
    QFile file2(filePath2);

    file2.open(QIODevice::ReadOnly | QIODevice::Text);
    QTextStream stream2(&file2);
    QString content2;
    content2=stream2.readAll();
    ui->textEdit_4->setPlainText(content2);
    file2.close();
}

void MainWindow::on_Font_size_up_clicked(){
    ui->textEdit->zoomIn();ui->textEdit->zoomIn();
    ui->textEdit_2->zoomIn();ui->textEdit_2->zoomIn();
    ui->textEdit_3->zoomIn();ui->textEdit_3->zoomIn();
}
void MainWindow::on_Font_size_down_clicked(){
    ui->textEdit->zoomOut();ui->textEdit->zoomOut();
    ui->textEdit_2->zoomOut();ui->textEdit_2->zoomOut();
    ui->textEdit_3->zoomOut();ui->textEdit_3->zoomOut();
}

void MainWindow::on_pushButton_2_clicked(){
    QString content = ui->textEdit_2->toPlainText();
    std::string response=AI(content.toUtf8().constData());
    size_t first_non_newline = response.find_first_not_of('\n');
    if (first_non_newline != std::string::npos)
        response=response.substr(first_non_newline);
    ui->textEdit_3->setPlainText(QString::fromStdString(response));
}

void MainWindow::on_picture_asking_clicked(){
    ui->textEdit_3->setPlainText(QString::fromStdString(picture_reading()));
}

void MainWindow::on_pushButton_clicked(){
    collect_information(user.toStdString(),pass.toStdString());
}

void MainWindow::on_email_clicked(){
    email *configWindow = new email;
    configWindow->show();
}

void MainWindow::on_pushButton_3_clicked(){
    // first_process();
    // process_ann();
    // converting();
    outlook();
}

void MainWindow::on_Log_in_clicked(){
    user = ui->textEdit_5->toPlainText();
    pass = ui->LineEdit_1->text();
    int sig=log(user.toStdString(),pass.toStdString());
    if(sig==-1){
        ui->LineEdit_1->setText("");
        ui->textEdit->setText("Your Name or Password is wrong. Please try again.");
    }
    else if(sig==1){
        ui->textEdit->setText("Log in successfully!");
    }
}
