#ifndef DOTA_ENGINE_H
#define DOTA_ENGINE_H

#include <string>
#include "Queue.h"
#include "Graph.h"

// Status Operasional Kurir
enum CourierState {
    COURIER_IDLE_AT_BASE,
    COURIER_DELIVERING,
    COURIER_RETURNING,
    COURIER_IDLE_AT_FIELD
};

// Data Hero dalam Pertandingan
struct Hero {
    int id;
    std::string name;
    std::string role;       // "Midlaner", "Carry", "Offlaner", "Soft Support", "Hard Support"
    int locationNodeId;     // Node lokasi di map Graph
    int gold;
    int itemsReceived;
    std::string avatar;     // Kode visual hero ("sf", "am", "axe", "rubick", "cm")
};

// Data Kurir
struct Courier {
    std::string name;
    int currentNodeId;
    CourierState state;
    bool hasItem;
    DeliveryOrder activeOrder;
    int speed;              // Kecepatan terbang dalam m/s (default 380)
};

// Riwayat Pengiriman
struct DeliveryHistoryItem {
    int orderId;
    std::string heroName;
    std::string itemName;
    int itemCost;
    std::string deliveredAt;
    std::string routeString;
    int totalDistance;      // Bobot jarak tempuh pengiriman (meter)
};

// Engine Permainan DOTA 2 - Courier Delivery System
class DotaEngine {
public:
    DotaMapGraph mapGraph;
    CourierQueue deliveryQueue;
    Courier courier;
    Hero heroes[5];
    int matchTimeSec;
    int totalDeliveries;
    int nextOrderId;

    // Riwayat Pengiriman (Maksimal 100 catatan)
    DeliveryHistoryItem history[100];
    int historyCount;

    DotaEngine();
    ~DotaEngine();

    void setupDotaMap();
    void setupHeroes();

    // 1. Tambah Pesanan (Subprogram 1) dengan pemilihan lokasi tujuan pengiriman
    bool beliItemDanPesanKurir(int heroId, const std::string& itemName, int cost, bool isPriority, int targetNodeId, std::string& outMsg);

    // Pindahkan Posisi Hero di Peta
    bool pindahkanHero(int heroId, int targetNodeId, std::string& outMsg);

    // 2. Batalkan Pesanan (Fitur Wajib)
    bool batalkanPesanan(int orderId, std::string& outMsg);

    // 3. Proses Pengiriman Kurir via ALGORITMA DIJKSTRA (Subprogram 2)
    bool prosesPengirimanKurir(std::string& routeMsg, int pathOut[], int& pathLen, int& totalDistance, int visitedOut[], int& visitedLen);

    // 4. Cari Rute Pengiriman menggunakan Dijkstra (Weighted Shortest Path)
    bool cariRuteDijkstra(int startId, int targetId, int pathOut[], int& pathLen, int& totalDistance, int visitedOut[], int& visitedLen);

    // 5. Cari Rute Pengiriman menggunakan BFS (Unweighted Fewest Hops)
    bool cariRuteBFS(int startId, int targetId, int pathOut[], int& pathLen, int visitedOut[], int& visitedLen);

    // 6. Kembalikan Kurir ke Base (Fountain)
    bool kembalikanKurirKeBase(std::string& routeMsg, int pathOut[], int& pathLen);

    // Format Data ke JSON untuk Konsumsi Frontend Website
    static std::string escapeJson(const std::string& input);
    std::string getStateAsJson();
    std::string getDijkstraRouteAsJson(int startId, int targetId);
    std::string getBfsRouteAsJson(int startId, int targetId);

    // Helper Import State (untuk pemuatan state dari Cloud DB / WASM)
    void resetMatchState();
    void setMatchMeta(int matchTimeSecVal, int totalDeliveriesVal, int nextOrderIdVal, int courierNodeId, int courierStateVal, int courierSpeedVal);
    void setHeroState(int heroId, int gold, int itemsReceived, int locationNodeId);
    void appendSavedOrder(int orderId, int heroId, const std::string& heroName, const std::string& itemName, int itemCost, bool isPriority, int targetNodeId, const std::string& timestamp);
    void appendSavedHistory(int orderId, const std::string& heroName, const std::string& itemName, int itemCost, const std::string& deliveredAt, const std::string& routeString, int totalDistance);

    // Update Waktu Pertandingan
    void tickSecond(int seconds = 30);
    std::string getFormattedTime() const;

    Hero* findHero(int heroId);
};

#endif // DOTA_ENGINE_H
