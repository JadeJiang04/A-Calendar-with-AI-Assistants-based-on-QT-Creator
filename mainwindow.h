#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDateTime>
#include <QApplication>
#include <QTimer>
#include <QTextEdit>
#include <QNetworkAccessManager>

QT_BEGIN_NAMESPACE
namespace Ui {class MainWindow;}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void update_time();

    void click_date();

private slots:
    void on_now_date_dateChanged(const QDate &date);

    void on_left_month_clicked();

    void on_right_month_clicked();

    void on_textEdit_textChanged();

    void on_Font_size_up_clicked();

    void on_Font_size_down_clicked();

    void on_pushButton_2_clicked();

    void on_picture_asking_clicked();

    void on_pushButton_clicked();

    void on_email_clicked();

    void on_pushButton_3_clicked();

    void on_Log_in_clicked();

private:
    Ui::MainWindow *ui;
    void provideAuthentication(QNetworkReply *reply, QAuthenticator *authenticator);
    void Init();
    void Init_Network();
    void date_change(const QDate &changedDate);
    void update_calendar(QDate nowdate,int firstday_week);
    void openFileInTextEdit(QTextEdit *textEdit, const QString &filePosition);
    QDate selectedDate;
    QString user,pass;
};
#endif // MAINWINDOW_H
