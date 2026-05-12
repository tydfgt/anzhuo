#include "src/mapgridmodel.h"
#include <QTimer>
#include <QRandomGenerator>

MapGridModel::MapGridModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_grid.fill(CellEmpty, m_rows * m_cols);
}

int MapGridModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_rows * m_cols;
}

QVariant MapGridModel::data(const QModelIndex &index, int role) const
{
    int r = index.row() / m_cols;
    int c = index.row() % m_cols;
    switch (role) {
    case CellTypeRole: return m_grid[idx(r, c)];
    case RowRole: return r;
    case ColRole: return c;
    }
    return QVariant();
}

QHash<int, QByteArray> MapGridModel::roleNames() const
{
    return {{CellTypeRole, "cellType"}, {RowRole, "row"}, {ColRole, "col"}};
}

void MapGridModel::setRows(int r)
{
    if (r == m_rows) return;
    beginResetModel();
    m_rows = r;
    m_grid.fill(CellEmpty, m_rows * m_cols);
    endResetModel();
    emit rowsChanged();
}

void MapGridModel::setCols(int c)
{
    if (c == m_cols) return;
    beginResetModel();
    m_cols = c;
    m_grid.fill(CellEmpty, m_rows * m_cols);
    endResetModel();
    emit colsChanged();
}

void MapGridModel::setCell(int row, int col, int type)
{
    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) return;
    m_grid[idx(row, col)] = type;
    QModelIndex i = index(row * m_cols + col);
    emit dataChanged(i, i, {CellTypeRole});
}

int MapGridModel::getCell(int row, int col) const
{
    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) return CellEmpty;
    return m_grid[idx(row, col)];
}

void MapGridModel::clearMap()
{
    beginResetModel();
    m_grid.fill(CellEmpty, m_rows * m_cols);
    m_agvRow = 10; m_agvCol = 1;
    endResetModel();
    emit agvPositionChanged();
}

void MapGridModel::generateDemoMap()
{
    beginResetModel();
    m_grid.fill(CellEmpty, m_rows * m_cols);

    // Border walls
    for (int c = 0; c < m_cols; ++c) { m_grid[idx(0, c)] = CellObstacle; m_grid[idx(m_rows-1, c)] = CellObstacle; }
    for (int r = 0; r < m_rows; ++r) { m_grid[idx(r, 0)] = CellObstacle; m_grid[idx(r, m_cols-1)] = CellObstacle; }

    // Internal structures
    int walls[][4] = {
        {2,3,6,3}, {2,6,5,6}, {3,10,7,10}, {2,14,5,14},
        {8,2,8,5}, {10,4,10,8}, {8,12,12,12}, {14,2,14,7},
        {13,9,13,13}, {10,15,15,15}, {16,5,18,5}, {16,10,18,10}
    };
    for (auto &w : walls) {
        for (int r = w[0]; r <= w[2]; ++r)
            for (int c = w[1]; c <= w[3]; ++c)
                if (r < m_rows && c < m_cols) m_grid[idx(r, c)] = CellObstacle;
    }

    m_agvRow = 1; m_agvCol = 1;
    m_grid[idx(m_agvRow, m_agvCol)] = CellAGV;
    m_grid[idx(18, 18)] = CellTarget;
    endResetModel();
    emit agvPositionChanged();
}

void MapGridModel::updateAGVPosition(int row, int col)
{
    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) return;
    if (m_agvRow >= 0 && m_agvRow < m_rows && m_agvCol >= 0 && m_agvCol < m_cols) {
        int oldCell = m_grid[idx(m_agvRow, m_agvCol)];
        if (oldCell == CellAGV) m_grid[idx(m_agvRow, m_agvCol)] = CellPath;
        QModelIndex oi = index(m_agvRow * m_cols + m_agvCol);
        emit dataChanged(oi, oi, {CellTypeRole});
    }
    m_agvRow = row; m_agvCol = col;
    m_grid[idx(row, col)] = CellAGV;
    QModelIndex ni = index(row * m_cols + col);
    emit dataChanged(ni, ni, {CellTypeRole});
    emit agvPositionChanged();
}

void MapGridModel::startMapping()
{
    m_mappingActive = true;
    m_mappingStep = 0;
    clearMap();
    emit mappingActiveChanged();
    simMappingStep();
}

void MapGridModel::stopMapping()
{
    m_mappingActive = false;
    emit mappingActiveChanged();
}

void MapGridModel::simMappingStep()
{
    if (!m_mappingActive) return;

    // Simulate LiDAR-like mapping: progressively reveal obstacles
    int r = 1 + m_mappingStep % (m_rows - 2);
    for (int c = 1; c < m_cols - 1; ++c) {
        int cell = m_grid[idx(r, c)];
        if (cell == CellEmpty && (QRandomGenerator::global()->bounded(7) == 0)) {
            m_grid[idx(r, c)] = CellObstacle;
            QModelIndex i = index(r * m_cols + c);
            emit dataChanged(i, i, {CellTypeRole});
        }
    }

    // Mark explored frontier
    for (int c = 1; c < m_cols - 1; ++c) {
        if (m_grid[idx(r, c)] == CellEmpty) {
            bool nearObs = false;
            for (int dr = -1; dr <= 1 && !nearObs; ++dr)
                for (int dc = -1; dc <= 1 && !nearObs; ++dc)
                    if (m_grid[idx(r+dr, c+dc)] == CellObstacle) nearObs = true;
            if (nearObs) {
                m_grid[idx(r, c)] = CellFrontier;
                QModelIndex i = index(r * m_cols + c);
                emit dataChanged(i, i, {CellTypeRole});
            }
        }
    }

    m_mappingStep++;
    if (m_mappingStep < m_rows - 2) {
        QTimer::singleShot(200, this, &MapGridModel::simMappingStep);
    } else {
        stopMapping();
    }
}
