#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QScrollArea>
#include <QTimer>

class PtzApiClient;

// ──────────────────────────────────────────
// MainWindow — 云台控制主界面 (Qt 6.8)
// ──────────────────────────────────────────
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // 连接管理
    void onConnect();

    // 方向控制 (长按 = 连续发送, 松开 = stop)
    void onDirPressed();
    void onDirReleased();

    // 变焦
    void onZoomIn();
    void onZoomOut();
    void onZoomStop();

    // 预置位
    void onSetPreset();
    void onGotoPreset();
    void onDelPreset();

    // 状态刷新
    void onRefreshStatus();

private:
    void buildUi();
    void applyStyle();
    QPushButton *createDirButton(const QString &text, const QString &direction);

    PtzApiClient       *m_api  = nullptr;

    // ─── 顶部：连接 ──────────────────────
    QLineEdit          *m_hostEdit  = nullptr;
    QPushButton        *m_connBtn   = nullptr;
    QLabel             *m_connStatus= nullptr;

    // ─── 方向摇杆 ────────────────────────
    QPushButton        *m_btnUp     = nullptr;
    QPushButton        *m_btnDown   = nullptr;
    QPushButton        *m_btnLeft   = nullptr;
    QPushButton        *m_btnRight  = nullptr;
    QPushButton        *m_btnStop   = nullptr;

    // ─── 变焦 ────────────────────────────
    QPushButton        *m_btnZoomIn = nullptr;
    QPushButton        *m_btnZoomOut= nullptr;

    // ─── 预置位 ──────────────────────────
    QSpinBox           *m_presetSpin = nullptr;
    QPushButton        *m_btnSetPreset = nullptr;
    QPushButton        *m_btnGotoPreset = nullptr;
    QPushButton        *m_btnDelPreset = nullptr;

    // ─── 状态 ────────────────────────────
    QPlainTextEdit     *m_statusText = nullptr;
    QPushButton        *m_btnRefresh = nullptr;

    // ─── 滚动区域 ────────────────────────
    QScrollArea        *m_scrollArea = nullptr;

    // ─── 长按方向定时器 ──────────────────
    QTimer             *m_pressTimer = nullptr;
    QString             m_curDirection;
};

#endif // MAINWINDOW_H
