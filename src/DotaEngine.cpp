#include "DotaEngine.h"
#include <sstream>
#include <iomanip>

DotaEngine::DotaEngine() {
    initMapGraph(mapGraph);
    initCourierQueue(deliveryQueue);
    matchTimeSec = 180; // 03:00
    totalDeliveries = 0;
    nextOrderId = 501;
    historyCount = 0;

    // Kurir mulai di Radiant Fountain
    courier.name = "Radiant Donkey Courier";
    courier.currentNodeId = 1;
    courier.state = COURIER_IDLE_AT_BASE;
    courier.hasItem = false;
    courier.speed = 380;

    setupDotaMap();
    setupHeroes();
}

DotaEngine::~DotaEngine() {
    clearCourierQueue(deliveryQueue);
    destroyMapGraph(mapGraph);
}

void DotaEngine::setupDotaMap() {
    // Inisialisasi Titik Peta DOTA 2 (Koordinat SVG 1000x800)
    addMapVertex(mapGraph, 1, "Radiant Fountain", "Base", 120, 680);
    addMapVertex(mapGraph, 2, "Radiant Mid T3", "Tower", 240, 560);
    addMapVertex(mapGraph, 3, "Radiant Mid T2", "Tower", 360, 460);
    addMapVertex(mapGraph, 4, "Radiant Mid T1", "Tower", 480, 380);
    addMapVertex(mapGraph, 5, "River Mid", "River", 560, 320);
    addMapVertex(mapGraph, 6, "Top Lane & Secret Shop", "SecretShop", 240, 220);
    addMapVertex(mapGraph, 7, "Bot Lane (Safelane)", "Jungle", 780, 620);
    addMapVertex(mapGraph, 8, "Roshan Pit", "Roshan", 680, 180);
    addMapVertex(mapGraph, 9, "Dire Mid T1", "Tower", 760, 260);
    addMapVertex(mapGraph, 10, "Dire Fountain", "Base", 880, 120);

    // Jalur Penerbangan Kurir (Edges dengan Bobot Jarak dalam Meter - Seimbang)
    // Jalur Utama Mid (total 1900m dari masing-masing Fountain ke River Mid)
    addFlightPath(mapGraph, 1, 2, 500);   // Radiant Fountain <-> Radiant Mid T3 (500m)
    addFlightPath(mapGraph, 2, 3, 480);   // Radiant Mid T3 <-> Radiant Mid T2 (480m)
    addFlightPath(mapGraph, 3, 4, 470);   // Radiant Mid T2 <-> Radiant Mid T1 (470m)
    addFlightPath(mapGraph, 4, 5, 450);   // Radiant Mid T1 <-> River Mid (450m)
    addFlightPath(mapGraph, 5, 9, 450);   // River Mid <-> Dire Mid T1 (450m)
    addFlightPath(mapGraph, 9, 10, 1450); // Dire Mid T1 <-> Dire Fountain (1450m)

    // Jalur Atas (Top Lane & Secret Shop)
    addFlightPath(mapGraph, 6, 2, 800);   // Top Lane & Secret Shop <-> Radiant Mid T3 (800m)
    addFlightPath(mapGraph, 6, 4, 750);   // Top Lane & Secret Shop <-> Radiant Mid T1 (750m)

    // Jalur Bawah (Bot Lane / Safelane)
    addFlightPath(mapGraph, 7, 1, 1000);  // Bot Lane (Safelane) <-> Radiant Fountain (1000m)
    addFlightPath(mapGraph, 7, 3, 700);   // Bot Lane (Safelane) <-> Radiant Mid T2 (700m)
    addFlightPath(mapGraph, 7, 8, 750);   // Bot Lane (Safelane) <-> Roshan Pit (750m)

    // Area Roshan Pit
    addFlightPath(mapGraph, 5, 8, 550);   // River Mid <-> Roshan Pit (550m)
    addFlightPath(mapGraph, 9, 8, 450);   // Dire Mid T1 <-> Roshan Pit (450m)
}

void DotaEngine::setupHeroes() {
    heroes[0] = { 1, "Shadow Fiend", "Midlaner", 5, 1200, 0, "sf" };       // River Mid
    heroes[1] = { 2, "Anti-Mage", "Carry", 7, 2400, 0, "am" };             // Bot Lane
    heroes[2] = { 3, "Axe", "Offlaner", 6, 1500, 0, "axe" };                // Top Lane
    heroes[3] = { 4, "Rubick", "Soft Support", 3, 850, 0, "rubick" };       // Mid T2
    heroes[4] = { 5, "Crystal Maiden", "Hard Support", 1, 600, 0, "cm" };   // Fountain
}

Hero* DotaEngine::findHero(int heroId) {
    for (int i = 0; i < 5; i++) {
        if (heroes[i].id == heroId) return &heroes[i];
    }
    return nullptr;
}

std::string DotaEngine::getFormattedTime() const {
    int mins = matchTimeSec / 60;
    int secs = matchTimeSec % 60;
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << mins << ":"
       << std::setfill('0') << std::setw(2) << secs;
    return ss.str();
}

void DotaEngine::tickSecond(int seconds) {
    matchTimeSec += seconds;
    for (int i = 0; i < 5; i++) {
        heroes[i].gold += (seconds / 30) * 50;
    }
}

// 1. Hero Membeli Item & Masuk Queue
bool DotaEngine::beliItemDanPesanKurir(int heroId, const std::string& itemName, int cost, bool isPriority, int targetNodeId, std::string& outMsg) {
    Hero* h = findHero(heroId);
    if (h == nullptr) {
        outMsg = "Hero tidak ditemukan!";
        return false;
    }

    if (cost < 0) {
        outMsg = "Harga item tidak valid!";
        return false;
    }

    if (h->gold < cost) {
        std::stringstream ss;
        ss << "Gold tidak cukup! (" << h->name << " punya: " << h->gold << "g, butuh: " << cost << "g)";
        outMsg = ss.str();
        return false;
    }

    h->gold -= cost;

    // Tentukan titik tujuan pengiriman (bisa dipilih bebas)
    int destNodeId = (targetNodeId > 0) ? targetNodeId : h->locationNodeId;
    MapVertexNode* destV = findVertex(mapGraph, destNodeId);
    if (destV == nullptr) {
        destNodeId = h->locationNodeId;
        destV = findVertex(mapGraph, destNodeId);
    }

    DeliveryOrder ord;
    ord.orderId = nextOrderId++;
    ord.heroId = h->id;
    ord.heroName = h->name;
    ord.itemName = itemName;
    ord.itemCost = cost;
    ord.heroLocationNodeId = destNodeId;
    ord.isPriority = isPriority;
    ord.timestamp = getFormattedTime();

    if (isPriority) {
        enqueuePriorityDelivery(deliveryQueue, ord);
    } else {
        enqueueDelivery(deliveryQueue, ord);
    }

    std::string destName = (destV ? destV->name : "Titik Peta #" + std::to_string(destNodeId));
    std::stringstream ss;
    ss << "Pesanan #" << ord.orderId << " (" << itemName << ") untuk " << h->name 
       << " [Tujuan: " << destName << "] berhasil ditambahkan ke antrean!";
    outMsg = ss.str();
    return true;
}

// Pindahkan Hero ke Titik Peta
bool DotaEngine::pindahkanHero(int heroId, int targetNodeId, std::string& outMsg) {
    Hero* h = findHero(heroId);
    if (h == nullptr) {
        outMsg = "Hero tidak ditemukan!";
        return false;
    }
    MapVertexNode* vn = findVertex(mapGraph, targetNodeId);
    if (vn == nullptr) {
        outMsg = "Titik peta tidak valid!";
        return false;
    }
    h->locationNodeId = targetNodeId;
    outMsg = h->name + " berpindah posisi ke [" + vn->name + "].";
    return true;
}

// 2. Membatalkan Pesanan dari Queue
bool DotaEngine::batalkanPesanan(int orderId, std::string& outMsg) {
    DeliveryOrder cancelled;
    bool success = cancelDeliveryOrder(deliveryQueue, orderId, cancelled);

    if (success) {
        Hero* h = findHero(cancelled.heroId);
        if (h != nullptr) {
            h->gold += cancelled.itemCost; // Refund gold
        }
        std::stringstream ss;
        ss << "Pesanan #" << orderId << " (" << cancelled.itemName << ") berhasil dibatalkan. Gold " 
           << cancelled.itemCost << "g dikembalikan ke " << cancelled.heroName << ".";
        outMsg = ss.str();
        return true;
    } else {
        outMsg = "Pesanan #" + std::to_string(orderId) + " tidak ditemukan di antrean!";
        return false;
    }
}

// 3. Proses Pengiriman Kurir menggunakan ALGORITMA DIJKSTRA (Shortest Weighted Path)
bool DotaEngine::prosesPengirimanKurir(std::string& routeMsg, int pathOut[], int& pathLen, int& totalDistance, int visitedOut[], int& visitedLen) {
    pathLen = 0;
    visitedLen = 0;
    totalDistance = 0;

    if (isCourierQueueEmpty(deliveryQueue)) {
        routeMsg = "Antrean kurir kosong. Tidak ada barang yang perlu diantar.";
        return false;
    }

    DeliveryOrder ord;
    dequeueDelivery(deliveryQueue, ord);

    courier.state = COURIER_DELIVERING;
    courier.hasItem = true;
    courier.activeOrder = ord;

    Hero* h = findHero(ord.heroId);
    int targetNodeId = ord.heroLocationNodeId; // Gunakan titik tujuan yang dipilih saat memesan
    if (h != nullptr) {
        h->locationNodeId = targetNodeId;
    }

    // Hitung rute terpendek dan terefisien dengan algoritma Dijkstra (memperhitungkan bobot jarak/meter)
    bool found = findCourierRouteDijkstra(mapGraph, courier.currentNodeId, targetNodeId, 
                                          pathOut, pathLen, totalDistance, visitedOut, visitedLen);

    if (!found) {
        if (ord.isPriority) {
            enqueuePriorityDelivery(deliveryQueue, ord);
        } else {
            enqueueDelivery(deliveryQueue, ord);
        }
        courier.hasItem = false;
        courier.state = (courier.currentNodeId == 1) ? COURIER_IDLE_AT_BASE : COURIER_IDLE_AT_FIELD;
        routeMsg = "Rute menuju titik tujuan tidak ditemukan! Pesanan dikembalikan ke antrean.";
        return false;
    }

    std::stringstream ss;
    ss << "Kurir berangkat mengantar " << ord.itemName << " ke " << ord.heroName 
       << " via Dijkstra (Bobot Jarak: " << totalDistance << "m).\n";

    ss << "Rute: ";
    for (int i = 0; i < pathLen; i++) {
        MapVertexNode* vn = findVertex(mapGraph, pathOut[i]);
        if (vn) ss << vn->name;
        if (i < pathLen - 1) ss << " -> ";
    }

    // Pindahkan kurir ke titik tujuan & perbarui status setelah selesai mengantar
    courier.currentNodeId = targetNodeId;
    courier.hasItem = false;
    courier.state = (targetNodeId == 1) ? COURIER_IDLE_AT_BASE : COURIER_IDLE_AT_FIELD;
    totalDeliveries++;

    if (h != nullptr) {
        h->itemsReceived++;
    }

    // Catat ke Riwayat Pengiriman (geser entri lama jika mencapai kapasitas 100)
    if (historyCount >= 100) {
        for (int i = 1; i < 100; i++) {
            history[i - 1] = history[i];
        }
        historyCount = 99;
    }
    history[historyCount].orderId = ord.orderId;
    history[historyCount].heroName = ord.heroName;
    history[historyCount].itemName = ord.itemName;
    history[historyCount].itemCost = ord.itemCost;
    history[historyCount].deliveredAt = getFormattedTime();
    history[historyCount].totalDistance = totalDistance;

    std::stringstream ssRoute;
    for (int i = 0; i < pathLen; i++) {
        MapVertexNode* vn = findVertex(mapGraph, pathOut[i]);
        if (vn) ssRoute << vn->name;
        if (i < pathLen - 1) ssRoute << " -> ";
    }
    history[historyCount].routeString = ssRoute.str();
    historyCount++;

    routeMsg = ss.str();
    return true;
}

// 4. Cari Rute Dijkstra Bebas (Weighted Shortest Path)
bool DotaEngine::cariRuteDijkstra(int startId, int targetId, int pathOut[], int& pathLen, int& totalDistance, int visitedOut[], int& visitedLen) {
    return findCourierRouteDijkstra(mapGraph, startId, targetId, pathOut, pathLen, totalDistance, visitedOut, visitedLen);
}

// 5. Cari Rute BFS Bebas (Inspector)
bool DotaEngine::cariRuteBFS(int startId, int targetId, int pathOut[], int& pathLen, int visitedOut[], int& visitedLen) {
    return findCourierRouteBFS(mapGraph, startId, targetId, pathOut, pathLen, visitedOut, visitedLen);
}

// 6. Kembalikan Kurir ke Base (Fountain)
bool DotaEngine::kembalikanKurirKeBase(std::string& routeMsg, int pathOut[], int& pathLen) {
    int dummyVisited[50];
    int dummyLen = 0;
    int dummyDist = 0;
    bool found = findCourierRouteDijkstra(mapGraph, courier.currentNodeId, 1, pathOut, pathLen, dummyDist, dummyVisited, dummyLen);

    courier.currentNodeId = 1;
    courier.state = COURIER_IDLE_AT_BASE;
    routeMsg = "Kurir berhasil kembali ke Radiant Fountain.";
    return found;
}

// Escape string agar aman diserialisasikan ke dalam literal JSON
std::string DotaEngine::escapeJson(const std::string& input) {
    std::stringstream ss;
    for (unsigned char c : input) {
        switch (c) {
            case '"':  ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b"; break;
            case '\f': ss << "\\f"; break;
            case '\n': ss << "\\n"; break;
            case '\r': ss << "\\r"; break;
            case '\t': ss << "\\t"; break;
            default:
                if (c < 0x20) {
                    ss << "\\u00"
                       << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)c
                       << std::dec << std::nouppercase;
                } else {
                    ss << c;
                }
                break;
        }
    }
    return ss.str();
}

// Serialisasi State ke JSON untuk REST API
std::string DotaEngine::getStateAsJson() {
    std::stringstream json;
    json << "{\n";
    json << "  \"matchTime\": \"" << escapeJson(getFormattedTime()) << "\",\n";
    json << "  \"matchTimeSec\": " << matchTimeSec << ",\n";
    json << "  \"totalDeliveries\": " << totalDeliveries << ",\n";
    json << "  \"nextOrderId\": " << nextOrderId << ",\n";

    // Kurir
    json << "  \"courier\": {\n";
    json << "    \"name\": \"" << escapeJson(courier.name) << "\",\n";
    json << "    \"currentNodeId\": " << courier.currentNodeId << ",\n";
    json << "    \"state\": " << (int)courier.state << ",\n";
    json << "    \"speed\": " << courier.speed << "\n";
    json << "  },\n";

    // Heroes
    json << "  \"heroes\": [\n";
    for (int i = 0; i < 5; i++) {
        json << "    {\n";
        json << "      \"id\": " << heroes[i].id << ",\n";
        json << "      \"name\": \"" << escapeJson(heroes[i].name) << "\",\n";
        json << "      \"role\": \"" << escapeJson(heroes[i].role) << "\",\n";
        json << "      \"locationNodeId\": " << heroes[i].locationNodeId << ",\n";
        json << "      \"gold\": " << heroes[i].gold << ",\n";
        json << "      \"itemsReceived\": " << heroes[i].itemsReceived << ",\n";
        json << "      \"avatar\": \"" << escapeJson(heroes[i].avatar) << "\"\n";
        json << "    }" << (i < 4 ? "," : "") << "\n";
    }
    json << "  ],\n";

    // Map Nodes
    json << "  \"nodes\": [\n";
    MapVertexNode* vn = mapGraph.headVertex;
    bool firstNode = true;
    while (vn != nullptr) {
        if (!firstNode) json << ",\n";
        json << "    {\n";
        json << "      \"id\": " << vn->id << ",\n";
        json << "      \"name\": \"" << escapeJson(vn->name) << "\",\n";
        json << "      \"zone\": \"" << escapeJson(vn->zoneType) << "\",\n";
        json << "      \"x\": " << vn->xPos << ",\n";
        json << "      \"y\": " << vn->yPos << "\n";
        json << "    }";
        firstNode = false;
        vn = vn->nextVertex;
    }
    json << "\n  ],\n";

    // Map Edges
    json << "  \"edges\": [\n";
    vn = mapGraph.headVertex;
    bool firstEdge = true;
    while (vn != nullptr) {
        MapEdgeNode* e = vn->edgeHead;
        while (e != nullptr) {
            if (vn->id < e->targetNodeId) { // Avoid duplicate edges in undirected graph
                if (!firstEdge) json << ",\n";
                json << "    { \"from\": " << vn->id << ", \"to\": " << e->targetNodeId << ", \"distance\": " << e->distance << " }";
                firstEdge = false;
            }
            e = e->next;
        }
        vn = vn->nextVertex;
    }
    json << "\n  ],\n";

    // Queue
    json << "  \"queue\": [\n";
    DeliveryQueueNode* qCurr = deliveryQueue.front;
    bool firstQ = true;
    while (qCurr != nullptr) {
        if (!firstQ) json << ",\n";
        MapVertexNode* destV = findVertex(mapGraph, qCurr->data.heroLocationNodeId);
        std::string destName = (destV ? destV->name : "Titik #" + std::to_string(qCurr->data.heroLocationNodeId));

        json << "    {\n";
        json << "      \"orderId\": " << qCurr->data.orderId << ",\n";
        json << "      \"heroId\": " << qCurr->data.heroId << ",\n";
        json << "      \"heroName\": \"" << escapeJson(qCurr->data.heroName) << "\",\n";
        json << "      \"itemName\": \"" << escapeJson(qCurr->data.itemName) << "\",\n";
        json << "      \"itemCost\": " << qCurr->data.itemCost << ",\n";
        json << "      \"targetNodeId\": " << qCurr->data.heroLocationNodeId << ",\n";
        json << "      \"targetNodeName\": \"" << escapeJson(destName) << "\",\n";
        json << "      \"isPriority\": " << (qCurr->data.isPriority ? "true" : "false") << ",\n";
        json << "      \"timestamp\": \"" << escapeJson(qCurr->data.timestamp) << "\"\n";
        json << "    }";
        firstQ = false;
        qCurr = qCurr->next;
    }
    json << "\n  ],\n";

    // History
    json << "  \"history\": [\n";
    for (int i = historyCount - 1; i >= 0; i--) { // Newest first
        json << "    {\n";
        json << "      \"orderId\": " << history[i].orderId << ",\n";
        json << "      \"heroName\": \"" << escapeJson(history[i].heroName) << "\",\n";
        json << "      \"itemName\": \"" << escapeJson(history[i].itemName) << "\",\n";
        json << "      \"itemCost\": " << history[i].itemCost << ",\n";
        json << "      \"deliveredAt\": \"" << escapeJson(history[i].deliveredAt) << "\",\n";
        json << "      \"route\": \"" << escapeJson(history[i].routeString) << "\",\n";
        json << "      \"totalDistance\": " << history[i].totalDistance << "\n";
        json << "    }" << (i > 0 ? "," : "") << "\n";
    }
    json << "  ]\n";

    json << "}";
    return json.str();
}

void DotaEngine::resetMatchState() {
    clearCourierQueue(deliveryQueue);
    matchTimeSec = 180;
    totalDeliveries = 0;
    nextOrderId = 501;
    historyCount = 0;
    courier.name = "Radiant Donkey Courier";
    courier.currentNodeId = 1;
    courier.state = COURIER_IDLE_AT_BASE;
    courier.hasItem = false;
    courier.speed = 380;
    setupHeroes();
}

void DotaEngine::setMatchMeta(int matchTimeSecVal, int totalDeliveriesVal, int nextOrderIdVal, int courierNodeId, int courierStateVal, int courierSpeedVal) {
    matchTimeSec = (matchTimeSecVal >= 0) ? matchTimeSecVal : 180;
    totalDeliveries = (totalDeliveriesVal >= 0) ? totalDeliveriesVal : 0;
    nextOrderId = (nextOrderIdVal > 0) ? nextOrderIdVal : 501;
    courier.currentNodeId = (findVertex(mapGraph, courierNodeId) != nullptr) ? courierNodeId : 1;
    if (courierStateVal >= COURIER_IDLE_AT_BASE && courierStateVal <= COURIER_IDLE_AT_FIELD) {
        courier.state = static_cast<CourierState>(courierStateVal);
    } else {
        courier.state = (courier.currentNodeId == 1) ? COURIER_IDLE_AT_BASE : COURIER_IDLE_AT_FIELD;
    }
    courier.speed = (courierSpeedVal > 0) ? courierSpeedVal : 380;
    courier.hasItem = false;
}

void DotaEngine::setHeroState(int heroId, int gold, int itemsReceived, int locationNodeId) {
    Hero* h = findHero(heroId);
    if (h == nullptr) return;
    h->gold = (gold >= 0) ? gold : 0;
    h->itemsReceived = (itemsReceived >= 0) ? itemsReceived : 0;
    if (locationNodeId > 0 && findVertex(mapGraph, locationNodeId) != nullptr) {
        h->locationNodeId = locationNodeId;
    }
}

void DotaEngine::appendSavedOrder(int orderId, int heroId, const std::string& heroName, const std::string& itemName, int itemCost, bool isPriority, int targetNodeId, const std::string& timestamp) {
    DeliveryOrder ord;
    ord.orderId = orderId;
    ord.heroId = heroId;
    ord.heroName = heroName;
    ord.itemName = itemName;
    ord.itemCost = (itemCost >= 0) ? itemCost : 0;
    ord.isPriority = isPriority;
    Hero* h = findHero(heroId);
    if (targetNodeId > 0 && findVertex(mapGraph, targetNodeId) != nullptr) {
        ord.heroLocationNodeId = targetNodeId;
    } else {
        ord.heroLocationNodeId = (h != nullptr) ? h->locationNodeId : 1;
    }
    ord.timestamp = timestamp.empty() ? getFormattedTime() : timestamp;
    if (orderId >= nextOrderId) {
        nextOrderId = orderId + 1;
    }
    if (ord.isPriority) {
        enqueuePriorityDelivery(deliveryQueue, ord);
    } else {
        enqueueDelivery(deliveryQueue, ord);
    }
}

void DotaEngine::appendSavedHistory(int orderId, const std::string& heroName, const std::string& itemName, int itemCost, const std::string& deliveredAt, const std::string& routeString, int totalDistance) {
    if (historyCount >= 100) return;
    DeliveryHistoryItem& item = history[historyCount++];
    item.orderId = orderId;
    item.heroName = heroName;
    item.itemName = itemName;
    item.itemCost = itemCost;
    item.deliveredAt = deliveredAt;
    item.routeString = routeString;
    item.totalDistance = totalDistance;
    if (orderId >= nextOrderId) {
        nextOrderId = orderId + 1;
    }
}

std::string DotaEngine::getDijkstraRouteAsJson(int startId, int targetId) {
    int path[50];
    int pathLen = 0;
    int totalDist = 0;
    int visited[50];
    int visitedLen = 0;

    bool found = cariRuteDijkstra(startId, targetId, path, pathLen, totalDist, visited, visitedLen);
    int flightTimeSec = (courier.speed > 0) ? (totalDist / courier.speed) : 0;
    if (courier.speed > 0 && (totalDist % courier.speed) != 0) flightTimeSec += 1;

    std::stringstream json;
    json << "{\n";
    json << "  \"found\": " << (found ? "true" : "false") << ",\n";
    json << "  \"algorithm\": \"Dijkstra (Weighted Shortest Path)\",\n";
    json << "  \"start\": " << startId << ",\n";
    json << "  \"target\": " << targetId << ",\n";
    json << "  \"totalDistance\": " << totalDist << ",\n";
    json << "  \"flightTimeSec\": " << flightTimeSec << ",\n";

    json << "  \"path\": [";
    for (int i = 0; i < pathLen; i++) {
        json << path[i] << (i < pathLen - 1 ? ", " : "");
    }
    json << "],\n";

    json << "  \"visited\": [";
    for (int i = 0; i < visitedLen; i++) {
        json << visited[i] << (i < visitedLen - 1 ? ", " : "");
    }
    json << "]\n";
    json << "}";
    return json.str();
}

std::string DotaEngine::getBfsRouteAsJson(int startId, int targetId) {
    int path[50];
    int pathLen = 0;
    int visited[50];
    int visitedLen = 0;

    bool found = cariRuteBFS(startId, targetId, path, pathLen, visited, visitedLen);

    std::stringstream json;
    json << "{\n";
    json << "  \"found\": " << (found ? "true" : "false") << ",\n";
    json << "  \"start\": " << startId << ",\n";
    json << "  \"target\": " << targetId << ",\n";

    json << "  \"path\": [";
    for (int i = 0; i < pathLen; i++) {
        json << path[i] << (i < pathLen - 1 ? ", " : "");
    }
    json << "],\n";

    json << "  \"visited\": [";
    for (int i = 0; i < visitedLen; i++) {
        json << visited[i] << (i < visitedLen - 1 ? ", " : "");
    }
    json << "]\n";
    json << "}";
    return json.str();
}
