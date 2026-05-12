#include "src/navigationengine.h"
#include "src/mapgridmodel.h"
#include <QVariant>
#include <QQueue>
#include <QSet>
#include <algorithm>
#include <cmath>

NavigationEngine::NavigationEngine(QObject *parent) : QObject(parent) {}

void NavigationEngine::setTarget(int row, int col)
{
    m_targetRow = row;
    m_targetCol = col;
    emit targetChanged();
}

void NavigationEngine::startNavigation(const QVariantList &gridFlat, int rows, int cols,
                                        int startRow, int startCol)
{
    if (m_targetRow < 0 || m_targetCol < 0) return;

    QVector<int> grid;
    grid.reserve(gridFlat.size());
    for (const auto &v : gridFlat) grid.append(v.toInt());

    QList<QPair<int,int>> path;
    if (m_algorithm == QStringLiteral("A*")) {
        path = astar(grid, rows, cols, startRow, startCol, m_targetRow, m_targetCol);
    } else {
        path = bfs(grid, rows, cols, startRow, startCol, m_targetRow, m_targetCol);
    }

    if (!path.isEmpty()) {
        m_navigating = true;
        emit navigatingChanged();
        emit pathGenerated(path);
    }
}

void NavigationEngine::stopNavigation()
{
    m_navigating = false;
    emit navigatingChanged();
}

void NavigationEngine::setAlgorithm(const QString &algo)
{
    if (m_algorithm == algo) return;
    m_algorithm = algo;
    emit algorithmChanged();
}

void NavigationEngine::onAGVPositionUpdated(int row, int col)
{
    Q_UNUSED(row) Q_UNUSED(col)
    // Future: re-plan if AGV deviates from path
}

int NavigationEngine::heuristic(int r1, int c1, int r2, int c2) const
{
    return abs(r1 - r2) + abs(c1 - c2);
}

QList<QPair<int,int>> NavigationEngine::astar(const QVector<int> &grid, int rows, int cols,
                                                int sr, int sc, int tr, int tc)
{
    struct Node {
        int r, c, g, f;
        bool operator>(const Node &o) const { return f > o.f; }
    };
    QHash<QPair<int,int>, QPair<int,int>> cameFrom;
    QHash<QPair<int,int>, int> gScore;
    QSet<QPair<int,int>> closed;

    auto key = [](int r, int c) { return qMakePair(r, c); };

    std::vector<Node> open;
    gScore[key(sr,sc)] = 0;
    open.push_back({sr, sc, 0, heuristic(sr, sc, tr, tc)});

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while (!open.empty()) {
        std::pop_heap(open.begin(), open.end(), std::greater<Node>());
        Node cur = open.back();
        open.pop_back();

        if (cur.r == tr && cur.c == tc) {
            QList<QPair<int,int>> path;
            auto k = key(tr, tc);
            while (cameFrom.contains(k)) {
                path.prepend(k);
                k = cameFrom[k];
            }
            path.prepend(key(sr, sc));
            return path;
        }

        if (closed.contains(key(cur.r, cur.c))) continue;
        closed.insert(key(cur.r, cur.c));

        for (int i = 0; i < 4; ++i) {
            int nr = cur.r + dr[i], nc = cur.c + dc[i];
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (grid[nr * cols + nc] == CellObstacle) continue;
            if (closed.contains(key(nr, nc))) continue;

            int ng = cur.g + 1;
            if (!gScore.contains(key(nr,nc)) || ng < gScore[key(nr,nc)]) {
                gScore[key(nr,nc)] = ng;
                cameFrom[key(nr,nc)] = key(cur.r, cur.c);
                open.push_back({nr, nc, ng, ng + heuristic(nr, nc, tr, tc)});
                std::push_heap(open.begin(), open.end(), std::greater<Node>());
            }
        }
    }
    return {};
}

QList<QPair<int,int>> NavigationEngine::bfs(const QVector<int> &grid, int rows, int cols,
                                              int sr, int sc, int tr, int tc)
{
    QHash<QPair<int,int>, QPair<int,int>> cameFrom;
    QSet<QPair<int,int>> visited;
    QQueue<QPair<int,int>> queue;

    auto key = [](int r, int c) { return qMakePair(r, c); };
    queue.enqueue(key(sr, sc));
    visited.insert(key(sr, sc));

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while (!queue.isEmpty()) {
        auto cur = queue.dequeue();
        if (cur.first == tr && cur.second == tc) {
            QList<QPair<int,int>> path;
            auto k = key(tr, tc);
            while (cameFrom.contains(k)) {
                path.prepend(k);
                k = cameFrom[k];
            }
            path.prepend(key(sr, sc));
            return path;
        }
        for (int i = 0; i < 4; ++i) {
            int nr = cur.first + dr[i], nc = cur.second + dc[i];
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (grid[nr * cols + nc] == CellObstacle) continue;
            auto nk = key(nr, nc);
            if (visited.contains(nk)) continue;
            visited.insert(nk);
            cameFrom[nk] = cur;
            queue.enqueue(nk);
        }
    }
    return {};
}
