#ifndef MAPGRIDMODEL_H
#define MAPGRIDMODEL_H

#include <QObject>
#include <QAbstractListModel>
#include <QHash>
#include <QPair>

enum CellType {
    CellEmpty = 0,
    CellObstacle = 1,
    CellPath = 2,
    CellAGV = 3,
    CellTarget = 4,
    CellExplored = 5,
    CellFrontier = 6
};

class MapGridModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int rows READ rows WRITE setRows NOTIFY rowsChanged)
    Q_PROPERTY(int cols READ cols WRITE setCols NOTIFY colsChanged)
    Q_PROPERTY(int agvRow READ agvRow NOTIFY agvPositionChanged)
    Q_PROPERTY(int agvCol READ agvCol NOTIFY agvPositionChanged)
    Q_PROPERTY(bool mappingActive READ mappingActive NOTIFY mappingActiveChanged)

public:
    enum Roles { CellTypeRole = Qt::UserRole + 1, RowRole, ColRole };

    explicit MapGridModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int rows() const { return m_rows; }
    int cols() const { return m_cols; }
    int agvRow() const { return m_agvRow; }
    int agvCol() const { return m_agvCol; }
    bool mappingActive() const { return m_mappingActive; }

    void setRows(int r);
    void setCols(int c);

    Q_INVOKABLE void setCell(int row, int col, int type);
    Q_INVOKABLE int getCell(int row, int col) const;
    Q_INVOKABLE void clearMap();
    Q_INVOKABLE void generateDemoMap();
    Q_INVOKABLE void startMapping();
    Q_INVOKABLE void stopMapping();

public slots:
    void updateAGVPosition(int row, int col);

signals:
    void rowsChanged();
    void colsChanged();
    void agvPositionChanged();
    void mappingActiveChanged();
    void mapUpdated();

private:
    int m_rows = 20;
    int m_cols = 20;
    int m_agvRow = 10;
    int m_agvCol = 1;
    bool m_mappingActive = false;
    QVector<int> m_grid;
    int m_mappingStep = 0;

    int idx(int r, int c) const { return r * m_cols + c; }
    void simMappingStep();
};

#endif
