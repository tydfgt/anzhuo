#ifndef NAVIGATIONENGINE_H
#define NAVIGATIONENGINE_H

#include <QObject>
#include <QList>
#include <QPair>
#include <QStack>

class NavigationEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool navigating READ navigating NOTIFY navigatingChanged)
    Q_PROPERTY(int targetRow READ targetRow NOTIFY targetChanged)
    Q_PROPERTY(int targetCol READ targetCol NOTIFY targetChanged)
    Q_PROPERTY(QString algorithm READ algorithm NOTIFY algorithmChanged)

public:
    explicit NavigationEngine(QObject *parent = nullptr);

    bool navigating() const { return m_navigating; }
    int targetRow() const { return m_targetRow; }
    int targetCol() const { return m_targetCol; }
    QString algorithm() const { return m_algorithm; }

    Q_INVOKABLE void setTarget(int row, int col);
    Q_INVOKABLE void startNavigation(const QVariantList &gridFlat, int rows, int cols,
                                      int startRow, int startCol);
    Q_INVOKABLE void stopNavigation();
    Q_INVOKABLE void setAlgorithm(const QString &algo);

public slots:
    void onAGVPositionUpdated(int row, int col);

signals:
    void pathGenerated(const QList<QPair<int,int>> &path);
    void navigatingChanged();
    void targetChanged();
    void algorithmChanged();
    void navigationProgress(int step, int total);

private:
    bool m_navigating = false;
    int m_targetRow = -1;
    int m_targetCol = -1;
    QString m_algorithm = QStringLiteral("A*");

    QList<QPair<int,int>> astar(const QVector<int> &grid, int rows, int cols,
                                 int sr, int sc, int tr, int tc);
    QList<QPair<int,int>> bfs(const QVector<int> &grid, int rows, int cols,
                               int sr, int sc, int tr, int tc);
    int heuristic(int r1, int c1, int r2, int c2) const;
};

#endif
