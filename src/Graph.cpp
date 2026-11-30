#include "Graph.h"

void initMapGraph(DotaMapGraph& g) {
    g.headVertex = nullptr;
    g.vertexCount = 0;
}

void addMapVertex(DotaMapGraph& g, int id, const std::string& name, const std::string& zone, int x, int y) {
    MapVertexNode* newV = new MapVertexNode;
    newV->id = id;
    newV->name = name;
    newV->zoneType = zone;
    newV->xPos = x;
    newV->yPos = y;
    newV->edgeHead = nullptr;
    newV->nextVertex = nullptr;

    if (g.headVertex == nullptr) {
        g.headVertex = newV;
    } else {
        MapVertexNode* curr = g.headVertex;
        while (curr->nextVertex != nullptr) {
            curr = curr->nextVertex;
        }
        curr->nextVertex = newV;
    }
    g.vertexCount++;
}

void addFlightPath(DotaMapGraph& g, int fromId, int toId, int distance, bool bidirectional) {
    MapVertexNode* fromV = findVertex(g, fromId);
    MapVertexNode* toV = findVertex(g, toId);

    if (fromV == nullptr || toV == nullptr) return;

    // Edge from -> to dengan bobot jarak (distance)
    MapEdgeNode* e1 = new MapEdgeNode;
    e1->targetNodeId = toId;
    e1->distance = distance;
    e1->next = fromV->edgeHead;
    fromV->edgeHead = e1;

    if (bidirectional) {
        MapEdgeNode* e2 = new MapEdgeNode;
        e2->targetNodeId = fromId;
        e2->distance = distance;
        e2->next = toV->edgeHead;
        toV->edgeHead = e2;
    }
}

MapVertexNode* findVertex(const DotaMapGraph& g, int id) {
    MapVertexNode* curr = g.headVertex;
    while (curr != nullptr) {
        if (curr->id == id) {
            return curr;
        }
        curr = curr->nextVertex;
    }
    return nullptr;
}

int getVertexCount(const DotaMapGraph& g) {
    return g.vertexCount;
}

// ALGORITMA UTAMA: DIJKSTRA
// Mencari rute kurir paling efisien berdasarkan akumulasi bobot jarak terkecil pada Graph
bool findCourierRouteDijkstra(const DotaMapGraph& g, int startId, int targetId, 
                             int pathOut[], int& pathLength, int& totalDistance,
                             int visitedOut[], int& visitedCount) {
    pathLength = 0;
    totalDistance = 0;
    visitedCount = 0;

    if (findVertex(g, startId) == nullptr || findVertex(g, targetId) == nullptr) {
        return false;
    }

    if (startId == targetId) {
        pathOut[0] = startId;
        pathLength = 1;
        totalDistance = 0;
        visitedOut[0] = startId;
        visitedCount = 1;
        return true;
    }

    const int MAX_NODES = 50;
    const int INF = 9999999;

    int nodeIds[MAX_NODES];
    int dist[MAX_NODES];
    int parent[MAX_NODES];
    bool visited[MAX_NODES];

    int n = 0;
    MapVertexNode* curr = g.headVertex;
    int startIndex = -1;
    int targetIndex = -1;

    while (curr != nullptr && n < MAX_NODES) {
        nodeIds[n] = curr->id;
        dist[n] = INF;
        parent[n] = -1;
        visited[n] = false;

        if (curr->id == startId) startIndex = n;
        if (curr->id == targetId) targetIndex = n;

        curr = curr->nextVertex;
        n++;
    }

    if (startIndex == -1 || targetIndex == -1) return false;

    dist[startIndex] = 0;

    for (int count = 0; count < n; count++) {
        int u = -1;
        int minDist = INF;
        for (int i = 0; i < n; i++) {
            if (!visited[i] && dist[i] < minDist) {
                minDist = dist[i];
                u = i;
            }
        }

        if (u == -1) break;

        visited[u] = true;
        visitedOut[visitedCount++] = nodeIds[u];

        if (u == targetIndex) break;

        MapVertexNode* uNode = findVertex(g, nodeIds[u]);
        if (uNode == nullptr) continue;

        MapEdgeNode* edge = uNode->edgeHead;
        while (edge != nullptr) {
            int vId = edge->targetNodeId;
            int vIdx = -1;
            for (int j = 0; j < n; j++) {
                if (nodeIds[j] == vId) {
                    vIdx = j;
                    break;
                }
            }

            if (vIdx != -1 && !visited[vIdx]) {
                if (dist[u] + edge->distance < dist[vIdx]) {
                    dist[vIdx] = dist[u] + edge->distance;
                    parent[vIdx] = u;
                }
            }
            edge = edge->next;
        }
    }

    if (dist[targetIndex] == INF) return false;

    totalDistance = dist[targetIndex];

    // Rekonstruksi rute terpendek dari targetIndex ke startIndex
    int tempPath[MAX_NODES];
    int tempLen = 0;
    int crawl = targetIndex;
    while (crawl != -1) {
        tempPath[tempLen++] = nodeIds[crawl];
        crawl = parent[crawl];
    }

    pathLength = tempLen;
    for (int i = 0; i < tempLen; i++) {
        pathOut[i] = tempPath[tempLen - 1 - i];
    }

    return true;
}

// ALGORITMA PEMBANDING: BFS (Breadth-First Search)
// Traversal level-by-level (unweighted shortest hops)
bool findCourierRouteBFS(const DotaMapGraph& g, int startId, int targetId, 
                         int pathOut[], int& pathLength, 
                         int visitedOut[], int& visitedCount) {
    pathLength = 0;
    visitedCount = 0;

    if (findVertex(g, startId) == nullptr || findVertex(g, targetId) == nullptr) {
        return false;
    }

    if (startId == targetId) {
        pathOut[0] = startId;
        pathLength = 1;
        visitedOut[0] = startId;
        visitedCount = 1;
        return true;
    }

    const int MAX_NODES = 50;
    int nodeIds[MAX_NODES];
    int parent[MAX_NODES];
    bool visited[MAX_NODES];

    int n = 0;
    MapVertexNode* curr = g.headVertex;
    int startIndex = -1;
    int targetIndex = -1;

    while (curr != nullptr && n < MAX_NODES) {
        nodeIds[n] = curr->id;
        parent[n] = -1;
        visited[n] = false;

        if (curr->id == startId) startIndex = n;
        if (curr->id == targetId) targetIndex = n;

        curr = curr->nextVertex;
        n++;
    }

    if (startIndex == -1 || targetIndex == -1) return false;

    int queue[MAX_NODES];
    int qFront = 0;
    int qRear = 0;

    queue[qRear++] = startIndex;
    visited[startIndex] = true;
    visitedOut[visitedCount++] = startId;

    bool found = false;

    while (qFront < qRear) {
        int uIdx = queue[qFront++];
        int uId = nodeIds[uIdx];

        if (uIdx == targetIndex) {
            found = true;
            break;
        }

        MapVertexNode* uNode = findVertex(g, uId);
        if (uNode == nullptr) continue;

        MapEdgeNode* edge = uNode->edgeHead;
        while (edge != nullptr) {
            int vId = edge->targetNodeId;
            int vIdx = -1;
            for (int i = 0; i < n; i++) {
                if (nodeIds[i] == vId) {
                    vIdx = i;
                    break;
                }
            }

            if (vIdx != -1 && !visited[vIdx]) {
                visited[vIdx] = true;
                parent[vIdx] = uIdx;
                visitedOut[visitedCount++] = vId;
                queue[qRear++] = vIdx;

                if (vIdx == targetIndex) {
                    found = true;
                    break;
                }
            }
            edge = edge->next;
        }
        if (found) break;
    }

    if (!found) return false;

    int tempPath[MAX_NODES];
    int tempLen = 0;
    int crawl = targetIndex;
    while (crawl != -1) {
        tempPath[tempLen++] = nodeIds[crawl];
        crawl = parent[crawl];
    }

    pathLength = tempLen;
    for (int i = 0; i < tempLen; i++) {
        pathOut[i] = tempPath[tempLen - 1 - i];
    }

    return true;
}

void destroyMapGraph(DotaMapGraph& g) {
    MapVertexNode* vCurr = g.headVertex;
    while (vCurr != nullptr) {
        MapEdgeNode* eCurr = vCurr->edgeHead;
        while (eCurr != nullptr) {
            MapEdgeNode* eNext = eCurr->next;
            delete eCurr;
            eCurr = eNext;
        }
        MapVertexNode* vNext = vCurr->nextVertex;
        delete vCurr;
        vCurr = vNext;
    }
    g.headVertex = nullptr;
    g.vertexCount = 0;
}
