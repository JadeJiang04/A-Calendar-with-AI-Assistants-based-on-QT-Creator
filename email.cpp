#include "email.h"
#include "ui_email.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QDir>
#include <QFileInfoList>
#include <QScrollArea>
#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QString>
#include "imap_client.cpp"
#include "parse_eml.cpp"

email::email(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::email)
{
    ui->setupUi(this);
    ui->spinBox->setValue(5);
    upB=5;
}

email::~email()
{
    delete ui;
}

void email::click_email(int id){
    id=mailnumbers-id+1;
    QString filePath(QDir::currentPath()+QString("/mails/%1.eml").arg(id));
    EMLParser parser(filePath.toStdString());
    std::string content;
    if (parser.parse()){
        content+="To: "+parser.getTo()+"\n";
        content+="From: "+parser.getFrom()+"\n";
        content+="Date: "+parser.getDate()+"\n";
        content+="Text Content: "+parser.getTextContent()+"\n";
    }
    ui->textEdit->setPlainText(QString::fromStdString(content));
}

std::string email::get_information(int pos){
    pos=mailnumbers-pos+1;
    QString filePath(QDir::currentPath()+QString("/mails/%1.eml").arg(pos));
    EMLParser parser(filePath.toStdString());
    parser.parse();
    return parser.getFrom()+"\n"+parser.getDate();
}

void email::on_Login_clicked(){
    QDir directory(QDir::currentPath()+"/mails");
    QStringList filters;
    filters << "*.eml";
    QFileInfoList fileList = directory.entryInfoList();
    foreach (QFileInfo fileInfo, fileList) {
        if (fileInfo.isFile()) {
            QString filePath = fileInfo.absoluteFilePath();
            if (QFile::remove(filePath)) {
                qDebug() << "File deleted successfully:" << filePath;
            } else {
                qDebug() << "Failed to delete file:" << filePath;
            }
        }
    }
    QString name=ui->textEdit_2->toPlainText();
    QString password=ui->textEdit_3->toPlainText();
    std::string u = "csc3002_demo@163.com";
    std::string p = "YR2gunjBv5fDQt48";
    mailnumbers = Collect_mails(upB,name.toStdString(),password.toStdString());
    if(mailnumbers==-1){
        ui->textEdit->setPlainText("Your Name or Password is wrong. Please try again.");
        ui->textEdit_3->setPlainText("");
    }
    else{
        ui->textEdit->setPlainText("");
        QWidget *scrollWidget = new QWidget;
        QVBoxLayout *layout = new QVBoxLayout(scrollWidget);

        for (int i = 1; i <= upB; ++i) {
            QPushButton * button;
            button = new QPushButton(QString("Buttom%1").arg(i));
            QString title;
            // title=QString::number(i);
            title=get_information(i).c_str();
            button->setText(title);
            layout->addWidget(button);
            connect(button,&QPushButton::clicked,[this,i](){this->click_email(i);});
        }
        // 设置滚动内容
        ui->scrollArea->setWidget(scrollWidget);
    }
}


void email::on_spinBox_valueChanged(int arg1){
    upB=arg1;
}

