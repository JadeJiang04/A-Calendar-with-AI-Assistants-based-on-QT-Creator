#ifndef EMAIL_H
#define EMAIL_H

#include <QWidget>
#include "mainwindow.h"

namespace Ui {
class email;
}

class email : public QWidget
{
    Q_OBJECT

public:
    explicit email(QWidget *parent = nullptr);
    ~email();

public slots:
    void click_email(int id);
    std::string get_information(int id);

private slots:
    void on_Login_clicked();

    void on_spinBox_valueChanged(int arg1);

private:
    Ui::email *ui;
    int mailnumbers;
    int upB=5;
};

#endif // EMAIL_H
