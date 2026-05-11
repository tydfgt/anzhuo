#include "mainwindow.h"
#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QApplication>
#include <QLineEdit>
#include <QScreen>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("主窗口 - Qt演示程序"));

    // 创建中心部件
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    // 欢迎标签
    QLabel *welcomeLabel = new QLabel(tr("欢迎使用Qt演示程序"), this);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #333; padding: 20px;");
    layout->addWidget(welcomeLabel);

    // 移动端按钮样式
    QString btnStyle =
        "QPushButton {"
        "  font-size: 18px; padding: 20px; min-height: 56px;"
        "  background-color: #2196F3; color: white; border: none;"
        "  border-radius: 8px;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #1976D2;"
        "}";

    // 打开子窗口按钮
    QPushButton *openSubBtn = new QPushButton(tr("打开子窗口"), this);
    openSubBtn->setStyleSheet(btnStyle);
    connect(openSubBtn, &QPushButton::clicked, this, &MainWindow::openSubWindow);
    layout->addWidget(openSubBtn);

    // 显示弹窗按钮
    QPushButton *showDialogBtn = new QPushButton(tr("显示弹窗"), this);
    showDialogBtn->setStyleSheet(btnStyle);
    connect(showDialogBtn, &QPushButton::clicked, this, &MainWindow::showDialog);
    layout->addWidget(showDialogBtn);

    // 关于按钮
    QString aboutStyle =
        "QPushButton {"
        "  font-size: 18px; padding: 20px; min-height: 56px;"
        "  background-color: #607D8B; color: white; border: none;"
        "  border-radius: 8px;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #455A64;"
        "}";
    QPushButton *aboutBtn = new QPushButton(tr("关于"), this);
    aboutBtn->setStyleSheet(aboutStyle);
    connect(aboutBtn, &QPushButton::clicked, this, &MainWindow::showAboutDialog);
    layout->addWidget(aboutBtn);

    layout->addStretch();

    setCentralWidget(centralWidget);

    // 子窗口
    subWindow = new SubWindow(this);
}

MainWindow::~MainWindow()
{
}

void MainWindow::openSubWindow()
{
    subWindow->showMaximized();
}

void MainWindow::showDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("自定义弹窗"));
    dialog.setModal(true);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    QLabel *label = new QLabel(tr("这是一个自定义对话框\n您可以在这里添加更多控件"), &dialog);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("font-size: 16px;");
    layout->addWidget(label);

    QLineEdit *lineEdit = new QLineEdit(&dialog);
    lineEdit->setPlaceholderText(tr("请输入内容..."));
    lineEdit->setStyleSheet("font-size: 16px; padding: 12px;");
    layout->addWidget(lineEdit);

    QPushButton *okButton = new QPushButton(tr("确定"), &dialog);
    okButton->setStyleSheet(
        "QPushButton { font-size: 18px; padding: 16px; min-height: 48px;"
        "  background-color: #4CAF50; color: white; border: none; border-radius: 8px; }"
        "QPushButton:pressed { background-color: #388E3C; }");
    layout->addWidget(okButton);
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() == QDialog::Accepted) {
        QMessageBox::information(this, tr("提示"),
            tr("您输入的内容是：%1").arg(lineEdit->text()));
    }
}

void MainWindow::showAboutDialog()
{
    QMessageBox::about(this, tr("关于"),
        tr("<h3>Qt演示程序</h3>"
           "<p>版本 1.0</p>"
           "<p>这是一个Qt演示程序，展示了：</p>"
           "<ul>"
           "<li>主窗口</li>"
           "<li>子窗口</li>"
           "<li>弹窗对话框</li>"
           "</ul>"
           "<p>支持中文界面</p>"));
}
