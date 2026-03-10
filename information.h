#ifndef INFORMATION_H
#define INFORMATION_H

#include <QFile>
#include <QApplication>
#include <QTextStream>
#include <QDebug>
#include <QString>
#include <QJsonDocument>
#include <QFileDialog>
#include <txt.h>

#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include "bb_spider.cpp"

int log(string username, string password);

void deleteFiles(const QString &folderPath) {
    QDir directory(folderPath);
    QStringList filters;
    filters << "*Activities.json";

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
}

void readTextFileLineByLine(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Unable to open the file.");
        return;
    }
    QTextStream stream(&file);
    QString title,Posted_on,Posted_by,Content;
    int type=0;
    while (!stream.atEnd()) {
        QString line = stream.readLine(),first;
        if(line.size()>=8)first = line.left(8);
        if (first == "Title:  "){
            QList<QString> words = Posted_on.split(" ");
            if(words.size()>=6){
                words[4].chop(1);
                QString fileName=words[2].left(3)+" "+words[3].left(3)+" "+words[4]+" "+words[5]+" Activities";
                QString filePath=(QString(QDir::currentPath()+"\\scheduleFile\\%1.json").arg(fileName));
                qDebug()<<filePath;
                QFile file_new(filePath);
                file_new.open(QIODevice::Append | QIODevice::Text);
                file_new.write(title.toUtf8()),file_new.write("\n");
                file_new.write(Content.toUtf8()),file_new.write("\n");
                file_new.write(Posted_by.toUtf8()),file_new.write("\n");
                file_new.write(Posted_on.toUtf8());
                file_new.close();
            }
            title.clear();
            QList<QString> processed=line.split("        ");
            title += processed[1];
            type=1;

        }
        else if (first == "Posted o"){
            Posted_on.clear();
            Posted_on += line;
            type=2;
        }
        else if (first == "Content:"){
            Content.clear();
            Content += line;
            type=3;
        }
        else if (first == "Posted b"){
            Posted_by.clear();
            Posted_by += line;
            type=4;
        }
        else if (type == 1)title += line + "\n";
        else if (type == 2)Posted_on += line + "\n";
        else if (type == 3)Content += line + "\n";
        else if (type == 4)Posted_by += line + "\n";
    }

    file.close();
}
void collect_information(string n,string p) {
    spider(n,p);
    QString filePath = "/announcements.txt";
    deleteFiles(QDir::currentPath()+"/scheduleFile");
    readTextFileLineByLine(QDir::currentPath()+filePath);
}
#endif // INFORMATION_H
