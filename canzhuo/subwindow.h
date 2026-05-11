#ifndef SUBWINDOW_H
#define SUBWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QGroupBox>

class SubWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit SubWindow(QWidget *parent = nullptr);
    ~SubWindow();

private slots:
    void onMessageBoxButtonClicked();
    void onInputDialogButtonClicked();
    void onColorDialogButtonClicked();
    void onFontDialogButtonClicked();

private:
    void setupUI();

    QTextEdit *textEdit;
    QComboBox *comboBox;
    QSpinBox *spinBox;
};

#endif // SUBWINDOW_H
