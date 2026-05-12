#include "mainwindow.h"
#include "apiclient.h"

#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QStatusBar>
#include <QGuiApplication>
#include <QInputMethod>
#include <QScreen>
#include <QJsonDocument>
#include <QJsonObject>

// ═══════════════════════════════════════════
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_api(new PtzApiClient(this))
    , m_pressTimer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("云台控制系统 - PTZ Controller"));

    // 移动端全屏；桌面端合理大小
#ifdef Q_OS_ANDROID
    showMaximized();
#else
    resize(880, 640);
#endif

    buildUi();
    applyStyle();

    // ── 长按方向：按住时每隔 150ms 发一次；松开时发 stop ──
    m_pressTimer->setInterval(150);
    connect(m_pressTimer, &QTimer::timeout, this, &MainWindow::onDirPressed);

    // ── 后端信号 ──────────────────────────
    connect(m_api, &PtzApiClient::actionFinished, this, [this](const QString &act, bool ok) {
        m_statusText->appendPlainText(
            QStringLiteral("[%1] %2").arg(ok ? "OK" : "FAIL", act));
        if (!ok) statusBar()->showMessage(QStringLiteral("操作失败：%1").arg(act), 3000);
    });

    connect(m_api, &PtzApiClient::statusReceived, this, [this](const QString &json) {
        QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
        if (doc.isObject()) {
            QString pretty = doc.toJson(QJsonDocument::Indented);
            m_statusText->appendPlainText(QStringLiteral("--- STATUS ---\n") + pretty);
        } else {
            m_statusText->appendPlainText(json);
        }
    });

    connect(m_api, &PtzApiClient::errorOccurred, this, [this](const QString &msg) {
        m_statusText->appendPlainText(QStringLiteral("[ERROR] ") + msg);
        statusBar()->showMessage(msg, 5000);
    });

    statusBar()->showMessage(QStringLiteral("就绪 — 请输入后端地址后点击连接"));

    // ── 移动端：键盘弹起时自动滚动到输入框 ──
    connect(qApp->inputMethod(), &QInputMethod::keyboardRectangleChanged,
            this, [this]() {
        if (m_scrollArea && m_hostEdit && m_hostEdit->hasFocus()) {
            m_scrollArea->ensureWidgetVisible(m_hostEdit, 0, 20);
        }
    });
}

MainWindow::~MainWindow() = default;

// ═══════════════════════════════════════════
// UI 搭建
// ═══════════════════════════════════════════
void MainWindow::buildUi()
{
    // ── 外层 ScrollArea（移动端关键！） ────
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    setCentralWidget(m_scrollArea);

    QWidget *central = new QWidget();
    m_scrollArea->setWidget(central);

    QVBoxLayout *root = new QVBoxLayout(central);
    root->setSpacing(10);
    root->setContentsMargins(10, 10, 10, 10);

    // ─── 第 1 行：连接栏 ────────────────────
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setSpacing(6);

        row->addWidget(new QLabel(QStringLiteral("后端：")));

        m_hostEdit = new QLineEdit();
        m_hostEdit->setPlaceholderText(QStringLiteral("192.168.1.100:5003"));
        m_hostEdit->setMinimumWidth(170);
        row->addWidget(m_hostEdit, 1);  // stretch 让它自适应

        m_connBtn = new QPushButton(QStringLiteral("连接"));
        m_connBtn->setObjectName(QStringLiteral("connBtn"));
        connect(m_connBtn, &QPushButton::clicked, this, &MainWindow::onConnect);
        row->addWidget(m_connBtn);

        m_connStatus = new QLabel(QStringLiteral("⚫ 未连接"));
        m_connStatus->setObjectName(QStringLiteral("connStatus"));
        row->addWidget(m_connStatus);

        row->addStretch();
        root->addLayout(row);
    }

    // ─── 第 2 行：主操作区 ──────────────────
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(10);

    // ─── 左侧：方向摇杆 ────────────────────
    {
        QGroupBox *g = new QGroupBox(QStringLiteral("🎯 方向"));
        QGridLayout *grid = new QGridLayout(g);
        grid->setSpacing(4);
        grid->setContentsMargins(8, 20, 8, 8);

        m_btnUp    = createDirButton(QStringLiteral("▲"), QStringLiteral("up"));
        m_btnDown  = createDirButton(QStringLiteral("▼"), QStringLiteral("down"));
        m_btnLeft  = createDirButton(QStringLiteral("◀"), QStringLiteral("left"));
        m_btnRight = createDirButton(QStringLiteral("▶"), QStringLiteral("right"));
        m_btnStop  = new QPushButton(QStringLiteral("⏹ 停"));

        for (auto *b : {m_btnUp, m_btnDown, m_btnLeft, m_btnRight, m_btnStop})
            b->setMinimumSize(58, 48);

        // 十字排列:
        grid->addWidget(m_btnUp,    0, 1);
        grid->addWidget(m_btnLeft,  1, 0);
        grid->addWidget(m_btnStop,  1, 1);
        grid->addWidget(m_btnRight, 1, 2);
        grid->addWidget(m_btnDown,  2, 1);

        m_btnStop->setObjectName(QStringLiteral("stopBtn"));
        connect(m_btnStop, &QPushButton::clicked, this, [this]() { m_api->ptzStop(); });

        body->addWidget(g);
    }

    // ─── 中间：变焦 & 预置位 ──────────────
    {
        QVBoxLayout *col = new QVBoxLayout();
        col->setSpacing(8);

        // 变焦
        {
            QGroupBox *g = new QGroupBox(QStringLiteral("🔍 变焦"));
            QVBoxLayout *v = new QVBoxLayout(g);
            m_btnZoomIn  = new QPushButton(QStringLiteral("放大"));
            m_btnZoomOut = new QPushButton(QStringLiteral("缩小"));
            m_btnZoomIn->setMinimumHeight(38);
            m_btnZoomOut->setMinimumHeight(38);

            connect(m_btnZoomIn, &QPushButton::pressed, this, &MainWindow::onZoomIn);
            connect(m_btnZoomIn, &QPushButton::released, this, &MainWindow::onZoomStop);
            connect(m_btnZoomOut, &QPushButton::pressed, this, &MainWindow::onZoomOut);
            connect(m_btnZoomOut, &QPushButton::released, this, &MainWindow::onZoomStop);

            v->addWidget(m_btnZoomIn);
            v->addWidget(m_btnZoomOut);
            col->addWidget(g);
        }

        // 预置位
        {
            QGroupBox *g = new QGroupBox(QStringLiteral("📍 预置位"));
            QVBoxLayout *v = new QVBoxLayout(g);

            m_presetSpin = new QSpinBox();
            m_presetSpin->setRange(1, 255);
            m_presetSpin->setValue(1);
            m_presetSpin->setPrefix(QStringLiteral("#"));
            m_presetSpin->setMinimumHeight(32);
            v->addWidget(m_presetSpin);

            m_btnSetPreset  = new QPushButton(QStringLiteral("设置"));
            m_btnGotoPreset = new QPushButton(QStringLiteral("调用"));
            m_btnDelPreset  = new QPushButton(QStringLiteral("删除"));
            m_btnDelPreset->setObjectName(QStringLiteral("delBtn"));

            connect(m_btnSetPreset,  &QPushButton::clicked, this, &MainWindow::onSetPreset);
            connect(m_btnGotoPreset, &QPushButton::clicked, this, &MainWindow::onGotoPreset);
            connect(m_btnDelPreset,  &QPushButton::clicked, this, &MainWindow::onDelPreset);

            v->addWidget(m_btnSetPreset);
            v->addWidget(m_btnGotoPreset);
            v->addWidget(m_btnDelPreset);
            col->addWidget(g);
        }

        body->addLayout(col);
    }

    // ─── 右侧：状态日志 ────────────────────
    {
        QGroupBox *g = new QGroupBox(QStringLiteral("📋 日志"));
        QVBoxLayout *v = new QVBoxLayout(g);

        m_statusText = new QPlainTextEdit();
        m_statusText->setReadOnly(true);
        m_statusText->setMaximumBlockCount(200);
        m_statusText->setPlaceholderText(QStringLiteral("操作日志…"));
        m_statusText->setMinimumHeight(100);
        v->addWidget(m_statusText, 1);

        m_btnRefresh = new QPushButton(QStringLiteral("🔄 刷新"));
        connect(m_btnRefresh, &QPushButton::clicked, this, &MainWindow::onRefreshStatus);
        v->addWidget(m_btnRefresh);

        body->addWidget(g, 1);   // stretch=1 自适应
    }

    root->addLayout(body, 1);
}

// ═══════════════════════════════════════════
// 创建方向按钮（带长按逻辑）
// ═══════════════════════════════════════════
QPushButton *MainWindow::createDirButton(const QString &text, const QString &dir)
{
    QPushButton *btn = new QPushButton(text);
    btn->setObjectName(QStringLiteral("dirBtn_") + dir);

    connect(btn, &QPushButton::pressed, this, [this, dir]() {
        m_curDirection = dir;
        m_pressTimer->start();
        // 立即发一次
        if (dir == QStringLiteral("up"))    m_api->ptzUp();
        if (dir == QStringLiteral("down"))  m_api->ptzDown();
        if (dir == QStringLiteral("left"))  m_api->ptzLeft();
        if (dir == QStringLiteral("right")) m_api->ptzRight();
    });

    connect(btn, &QPushButton::released, this, &MainWindow::onDirReleased);

    return btn;
}

// ═══════════════════════════════════════════
// 样式表
// ═══════════════════════════════════════════
void MainWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(R"(
        /* ── 全局 ───────────────────────── */
        QMainWindow {
            background-color: #1a1d23;
            color: #e0e0e0;
        }
        QWidget {
            font-size: 14px;
            font-family: sans-serif;
        }
        QScrollArea {
            background-color: #1a1d23;
            border: none;
        }

        /* ── 分组框 ─────────────────────── */
        QGroupBox {
            font-weight: bold;
            font-size: 14px;
            color: #c8d6e5;
            border: 2px solid #3a3f4b;
            border-radius: 8px;
            margin-top: 14px;
            padding-top: 18px;
            background: #22252d;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 6px;
            color: #74b9ff;
        }

        /* ── 普通按钮 ───────────────────── */
        QPushButton {
            border: 2px solid #4a5060;
            border-radius: 6px;
            padding: 8px 12px;
            background: #2d3139;
            color: #e8e8e8;
            font-size: 13px;
            font-weight: bold;
        }
        QPushButton:hover {
            background: #3d4450;
            border-color: #74b9ff;
            color: #ffffff;
        }
        QPushButton:pressed {
            background: #4a5568;
            border-color: #a0c4ff;
        }

        /* ── 方向键 ─────────────────────── */
        QPushButton[objectName^="dirBtn_"] {
            font-size: 22px;
            font-weight: bold;
            color: #ffffff;
            background: qlineargradient(x1:0,y1:0, x2:0,y2:1,
                stop:0 #3b82f6, stop:1 #2563eb);
            border: 2px solid #60a5fa;
            border-radius: 8px;
            padding: 10px 16px;
        }
        QPushButton[objectName^="dirBtn_"]:hover {
            background: qlineargradient(x1:0,y1:0, x2:0,y2:1,
                stop:0 #60a5fa, stop:1 #3b82f6);
            border-color: #93c5fd;
        }
        QPushButton[objectName^="dirBtn_"]:pressed {
            background: #1d4ed8;
            border-color: #bfdbfe;
        }

        /* ── 停止按钮 ───────────────────── */
        QPushButton#stopBtn {
            background: #dc2626;
            color: white;
            font-size: 15px;
            font-weight: bold;
            border: 2px solid #f87171;
            border-radius: 8px;
        }
        QPushButton#stopBtn:hover {
            background: #ef4444;
            border-color: #fca5a5;
        }
        QPushButton#stopBtn:pressed {
            background: #b91c1c;
        }

        /* ── 输入控件 ───────────────────── */
        QLineEdit, QSpinBox, QPlainTextEdit {
            border: 2px solid #4a5060;
            border-radius: 5px;
            padding: 6px 10px;
            font-size: 14px;
            background: #1e2028;
            color: #e0e0e0;
            selection-background-color: #3b82f6;
        }
        QLineEdit:focus, QSpinBox:focus {
            border-color: #74b9ff;
            background: #252830;
        }

        /* ── 标签 ───────────────────────── */
        QLabel {
            color: #c8d6e5;
            font-size: 14px;
        }
        QLabel#connStatus {
            font-weight: bold;
            font-size: 13px;
        }

        /* ── 连接按钮 ───────────────────── */
        QPushButton#connBtn {
            background: qlineargradient(x1:0,y1:0, x2:0,y2:1,
                stop:0 #10b981, stop:1 #059669);
            color: white;
            font-weight: bold;
            font-size: 13px;
            border: 2px solid #34d399;
            padding: 8px 16px;
        }
        QPushButton#connBtn:hover {
            background: qlineargradient(x1:0,y1:0, x2:0,y2:1,
                stop:0 #34d399, stop:1 #10b981);
            border-color: #6ee7b7;
        }

        /* ── 状态栏 ─────────────────────── */
        QStatusBar {
            background: #181a1f;
            color: #a0aec0;
            font-size: 13px;
            border-top: 1px solid #3a3f4b;
        }

        /* ── SpinBox 按钮 ──────────────── */
        QSpinBox::up-button, QSpinBox::down-button {
            background: #3a3f4b;
            border-radius: 3px;
            width: 22px;
        }
        QSpinBox::up-button:hover, QSpinBox::down-button:hover {
            background: #4a5568;
        }
    )"));
}

// ═══════════════════════════════════════════
// 槽函数实现
// ═══════════════════════════════════════════

void MainWindow::onConnect()
{
    QString text = m_hostEdit->text().trimmed();
    if (text.isEmpty()) return;

    QString host = text;
    quint16 port = 5000;
    int colon = text.lastIndexOf(':');
    if (colon != -1) {
        port = static_cast<quint16>(text.mid(colon + 1).toUShort());
        host = text.left(colon);
    }
    m_api->setBaseUrl(host, port);
    m_connStatus->setText(QStringLiteral("🟢 已连接 %1:%2").arg(host).arg(port));
    m_connStatus->setStyleSheet(QStringLiteral("color:#27ae60;"));
    statusBar()->showMessage(QStringLiteral("已连接到 %1:%2").arg(host).arg(port), 3000);
    m_statusText->appendPlainText(
        QStringLiteral("[INFO] 已切换至 %1:%2").arg(host).arg(port));
}

void MainWindow::onDirPressed()
{
    if (m_curDirection == QStringLiteral("up"))    m_api->ptzUp();
    if (m_curDirection == QStringLiteral("down"))  m_api->ptzDown();
    if (m_curDirection == QStringLiteral("left"))  m_api->ptzLeft();
    if (m_curDirection == QStringLiteral("right")) m_api->ptzRight();
}

void MainWindow::onDirReleased()
{
    m_pressTimer->stop();
    m_api->ptzStop();
}

void MainWindow::onZoomIn()
{
    // 长按期间定时发送
    m_pressTimer->disconnect();
    connect(m_pressTimer, &QTimer::timeout, this, [this]() { m_api->zoomIn(); });
    m_pressTimer->start();
    m_api->zoomIn();
}

void MainWindow::onZoomOut()
{
    m_pressTimer->disconnect();
    connect(m_pressTimer, &QTimer::timeout, this, [this]() { m_api->zoomOut(); });
    m_pressTimer->start();
    m_api->zoomOut();
}

void MainWindow::onZoomStop()
{
    m_pressTimer->stop();
    m_api->ptzStop();
}

void MainWindow::onSetPreset()
{
    m_api->setPreset(m_presetSpin->value());
}

void MainWindow::onGotoPreset()
{
    m_api->gotoPreset(m_presetSpin->value());
}

void MainWindow::onDelPreset()
{
    m_api->delPreset(m_presetSpin->value());
}

void MainWindow::onRefreshStatus()
{
    m_api->queryStatus();
}
