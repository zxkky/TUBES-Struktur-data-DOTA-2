#ifndef DOTA_GRAPH_H
#define DOTA_GRAPH_H

#include <string>

// Node untuk Edge Adjacency List (Jalur Udara / Darat Kurir dengan Bobot Jarak)
struct MapEdgeNode {
    int targetNodeId;
    int distance;            // Bobot jarak jalur dalam meter (misal: 450m, 850m)
    MapEdgeNode* next;
};

// Node Titik Peta DOTA 2 (Vertex dalam Graph)
struct MapVertexNode {
    int id;
    std::string name;        // Contoh: "Radiant Fountain", "Mid T1", "River Mid", "Secret Shop"
    std::string zoneType;    // "Base", "Tower", "River", "Jungle", "SecretShop", "Roshan"
    int xPos, yPos;          // Koordinat 2D untuk visualisasi peta SVG
    
    // Pointer Adjacency List ke titik map yang terhubung
    MapEdgeNode* edgeHead;
    
    // Pointer ke vertex berikutnya dalam linked list graph
    MapVertexNode* nextVertex;
};

// ADT Graph Peta DOTA 2 (Weighted Graph)
struct DotaMapGraph {
    MapVertexNode* headVertex;
    int vertexCount;
};

// Operasi Primitif Graph
void initMapGraph(DotaMapGraph& g);
void addMapVertex(DotaMapGraph& g, int id, const std::string& name, const std::string& zone, int x, int y);
void addFlightPath(DotaMapGraph& g, int fromId, int toId, int distance, bool bidirectional = true);
MapVertexNode* findVertex(const DotaMapGraph& g, int id);
int getVertexCount(const DotaMapGraph& g);

// ALGORITMA UTAMA: DIJKSTRA (Mencari rute pengiriman kurir paling efisien berdasarkan bobot jarak terkecil)
// - pathOut: array rute terpendek dari startId ke targetId
// - pathLength: jumlah node dalam rute
// - totalDistance: akumulasi bobot jarak terpendek (meter)
// - visitedOut: urutan eksplorasi node selama relaksasi Dijkstra
// - visitedCount: jumlah node yang dieksplorasi
bool findCourierRouteDijkstra(const DotaMapGraph& g, int startId, int targetId, 
                             int pathOut[], int& pathLength, int& totalDistance,
                             int visitedOut[], int& visitedCount);

// ALGORITMA PEMBANDING: BFS (Breadth-First Search - rute berdasarkan hop/lompatan unweighted)
bool findCourierRouteBFS(const DotaMapGraph& g, int startId, int targetId, 
                         int pathOut[], int& pathLength, 
                         int visitedOut[], int& visitedCount);

void destroyMapGraph(DotaMapGraph& g);

#endif // DOTA_GRAPH_H
