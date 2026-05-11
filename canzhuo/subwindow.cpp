#include "subwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QInputDialog>
#include <QColorDialog>
#include <QFontDialog>
#include <QStatusBar>
#include <QScrollArea>
#include <QPushButton>

SubWindow::SubWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("子窗口"));

    setupUI();

    statusBar()->showMessage(tr("子窗口已就绪"));
}

SubWindow::~SubWindow()
{
}

void SubWindow::setupUI()
{
    // 使用滚动区域作为中心部件，确保小屏幕也能浏览
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);

    QWidget *contentWidget = new QWidget(scrollArea);
    QVBoxLayout *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    // 信息标签
    QLabel *infoLabel = new QLabel(tr("子窗口 - 包含多个控件和按钮"), this);
    infoLabel->setAlignment(Qt::AlignCenter);
    infoLabel->setStyleSheet("font-size: 18px; font-weight: bold; padding: 12px; background-color: #E3F2FD; border-radius: 8px;");
    mainLayout->addWidget(infoLabel);

    // 输入控件组
    QGroupBox *inputGroup = new QGroupBox(tr("输入控件"), this);
    inputGroup->setStyleSheet("QGroupBox { font-size: 16px; font-weight: bold; }");
    QVBoxLayout *inputLayout = new QVBoxLayout(inputGroup);

    // 下拉框
    QLabel *comboLabel = new QLabel(tr("选择选项："), this);
    comboLabel->setStyleSheet("font-size: 16px;");
    comboBox = new QComboBox(this);
    comboBox->addItem(tr("选项一"));
    comboBox->addItem(tr("选项二"));
    comboBox->addItem(tr("选项三"));
    comboBox->addItem(tr("选项四"));
    comboBox->setStyleSheet("font-size: 16px; padding: 10px; min-height: 44px;");
    inputLayout->addWidget(comboLabel);
    inputLayout->addWidget(comboBox);

    // 数字输入
    QLabel *spinLabel = new QLabel(tr("数值："), this);
    spinLabel->setStyleSheet("font-size: 16px;");
    spinBox = new QSpinBox(this);
    spinBox->setRange(0, 100);
    spinBox->setValue(50);
    spinBox->setStyleSheet("font-size: 16px; padding: 10px; min-height: 44px;");
    inputLayout->addWidget(spinLabel);
    inputLayout->addWidget(spinBox);

    mainLayout->addWidget(inputGroup);

    // 文本编辑区
    QGroupBox *textGroup = new QGroupBox(tr("文本编辑区"), this);
    textGroup->setStyleSheet("QGroupBox { font-size: 16px; font-weight: bold; }");
    QVBoxLayout *textLayout = new QVBoxLayout(textGroup);
    textEdit = new QTextEdit(this);
    textEdit->setPlaceholderText(tr("在这里输入文本..."));
    textEdit->setStyleSheet("font-size: 16px; min-height: 120px;");
    textLayout->addWidget(textEdit);
    mainLayout->addWidget(textGroup);

    // 弹窗按钮组
    QGroupBox *dialogGroup = new QGroupBox(tr("弹窗测试"), this);
    dialogGroup->setStyleSheet("QGroupBox { font-size: 16px; font-weight: bold; }");
    QVBoxLayout *dialogLayout = new QVBoxLayout(dialogGroup);

    QString btnStyle =
        "QPushButton {"
        "  font-size: 16px; padding: 16px; min-height: 48px;"
        "  background-color: #FF9800; color: white; border: none;"
        "  border-radius: 8px;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #F57C00;"
        "}";

    QPushButton *msgButton = new QPushButton(tr("消息框"), this);
    msgButton->setStyleSheet(btnStyle);
    connect(msgButton, &QPushButton::clicked, this, &SubWindow::onMessageBoxButtonClicked);
    dialogLayout->addWidget(msgButton);

    QPushButton *inputButton = new QPushButton(tr("输入对话框"), this);
    inputButton->setStyleSheet(btnStyle);
    connect(inputButton, &QPushButton::clicked, this, &SubWindow::onInputDialogButtonClicked);
    dialogLayout->addWidget(inputButton);

    QPushButton *colorButton = new QPushButton(tr("颜色选择"), this);
    colorButton->setStyleSheet(btnStyle);
    connect(colorButton, &QPushButton::clicked, this, &SubWindow::onColorDialogButtonClicked);
    dialogLayout->addWidget(colorButton);

    QPushButton *fontButton = new QPushButton(tr("字体选择"), this);
    fontButton->setStyleSheet(btnStyle);
    connect(fontButton, &QPushButton::clicked, this, &SubWindow::onFontDialogButtonClicked);
    dialogLayout->addWidget(fontButton);

    mainLayout->addWidget(dialogGroup);
    mainLayout->addStretch();

    scrollArea->setWidget(contentWidget);
    setCentralWidget(scrollArea);
}

void SubWindow::onMessageBoxButtonClicked()
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle(tr("消息框"));
    msgBox.setText(tr("这是一个消息框演示"));
    msgBox.setInformativeText(tr("您想继续操作吗？"));
    QPushButton *yesBtn = msgBox.addButton(tr("是"), QMessageBox::YesRole);
    QPushButton *noBtn = msgBox.addButton(tr("否"), QMessageBox::NoRole);
    QPushButton *cancelBtn = msgBox.addButton(tr("取消"), QMessageBox::RejectRole);
    msgBox.setDefaultButton(yesBtn);

    msgBox.exec();
    QString result;
    if (msgBox.clickedButton() == yesBtn)
        result = tr("您选择了【是】");
    else if (msgBox.clickedButton() == noBtn)
        result = tr("您选择了【否】");
    else if (msgBox.clickedButton() == cancelBtn)
        result = tr("您选择了【取消】");
    else
        result = tr("未知选择");

    statusBar()->showMessage(result);
    textEdit->append(result);
}

void SubWindow::onInputDialogButtonClicked()
{
    bool ok;
    QString text = QInputDialog::getText(this, tr("输入对话框"),
                                         tr("请输入您的名字："), QLineEdit::Normal,
                                         tr("默认文本"), &ok);
    if (ok && !text.isEmpty()) {
        QString message = tr("您输入的名字是：%1").arg(text);
        statusBar()->showMessage(message);
        textEdit->append(message);
    }

    int value = QInputDialog::getInt(this, tr("整数输入"),
                                     tr("请输入一个数字（0-100）："),
                                     50, 0, 100, 1, &ok);
    if (ok) {
        QString message = tr("您输入的数字是：%1").arg(value);
        statusBar()->showMessage(message);
        textEdit->append(message);
    }
}

void SubWindow::onColorDialogButtonClicked()
{
    QColor color = QColorDialog::getColor(Qt::white, this, tr("选择颜色"));
    if (color.isValid()) {
        QString message = tr("您选择的颜色：RGB(%1, %2, %3)")
            .arg(color.red()).arg(color.green()).arg(color.blue());
        statusBar()->showMessage(message);
        textEdit->append(message);

        QString style = QString("background-color: %1;").arg(color.name());
        textEdit->setStyleSheet(style);
    }
}

void SubWindow::onFontDialogButtonClicked()
{
    bool ok;
    QFont font = QFontDialog::getFont(&ok, textEdit->font(), this, tr("选择字体"));
    if (ok) {
        textEdit->setFont(font);
        QString message = tr("字体已更改为：%1，大小：%2")
            .arg(font.family()).arg(font.pointSize());
        statusBar()->showMessage(message);
        textEdit->append(message);
    }
}
