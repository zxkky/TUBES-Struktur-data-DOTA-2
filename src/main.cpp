#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <limits>
#include <string>
#include <ctime>
#include <cstdlib>
#include "Queue.h"
#include "Graph.h"
#include "DotaEngine.h"
#include "Database.h"
#include "HttpServer.h"

static bool readIntInput(int& outVal) {
    if (std::cin >> outVal) return true;
    if (std::cin.eof()) return false;
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return false;
}

void runDotaConsoleMode(DotaEngine& engine, DotaDatabase& db) {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n======================================================\n";
        std::cout << "          DOTA 2 - COURIER DELIVERY (CONSOLE)         \n";
        std::cout << "======================================================\n";
        std::cout << " Waktu: " << engine.getFormattedTime()
                  << " | Antrean Kurir: " << getCourierQueueCount(engine.deliveryQueue) << " item"
                  << " | Total Pengiriman: " << engine.totalDeliveries << "\n";
        std::cout << " Posisi Kurir: ";
        MapVertexNode* vn = findVertex(engine.mapGraph, engine.courier.currentNodeId);
        if (vn) std::cout << vn->name;
        std::cout << " (Speed: " << engine.courier.speed << ")\n";
        std::cout << "------------------------------------------------------\n";
        std::cout << " 1. Beli Item Hero & Pesan Pengiriman (Enqueue)\n";
        std::cout << " 2. Batalkan Pesanan dari Antrean (Cancel Order)\n";
        std::cout << " 3. Terbangkan Kurir via Algoritma DIJKSTRA (Dequeue & Deliver)\n";
        std::cout << " 4. Tampilkan Antrean & Status Semua Hero\n";
        std::cout << " 5. Cari Rute Dijkstra vs BFS (Simulator Jalur & Bobot Jarak)\n";
        std::cout << " 6. Lihat Riwayat Pengiriman (Delivery History)\n";
        std::cout << " 7. Kembalikan Kurir ke Base (Fountain)\n";
        std::cout << " 8. Maju Waktu (+30s Passive Gold)\n";
        std::cout << " 9. Simpan Status ke Database SQLite\n";
        std::cout << " 10. Muat Status dari Database SQLite\n";
        std::cout << " 0. Keluar\n";
        std::cout << "------------------------------------------------------\n";
        std::cout << "Pilihan Anda: ";

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::string dummy;
            std::cin >> dummy;
            continue;
        }

        switch (choice) {
        case 1: {
            std::cout << "\n--- Daftar Hero di Tim ---\n";
            for (int i = 0; i < 5; i++) {
                std::cout << "  " << engine.heroes[i].id << ". " << engine.heroes[i].name 
                          << " (" << engine.heroes[i].role << ") - Gold: " 
                          << engine.heroes[i].gold << "g\n";
            }
            std::cout << "Pilih ID Hero: ";
            int hId;
            if (!readIntInput(hId)) {
                std::cout << "Input ID Hero tidak valid!\n";
                break;
            }

            std::cout << "\nKatalog Item:\n";
            std::cout << "  1. Bottle (675g) *PRIORITAS*\n";
            std::cout << "  2. Healing Salve (100g) *PRIORITAS*\n";
            std::cout << "  3. Observer Ward (0g) *PRIORITAS*\n";
            std::cout << "  4. Power Treads (1400g)\n";
            std::cout << "  5. Blink Dagger (2250g)\n";
            std::cout << "  6. Black King Bar (4050g)\n";
            std::cout << "  7. Aghanim's Scepter (4200g)\n";
            std::cout << "  8. Divine Rapier (5600g)\n";
            std::cout << "Pilih nomor item: ";
            int itemChoice;
            if (!readIntInput(itemChoice)) {
                std::cout << "Input nomor item tidak valid!\n";
                break;
            }

            std::string iName;
            int cost = 0;
            bool isPrio = false;
            if (itemChoice == 1) { iName = "Bottle"; cost = 675; isPrio = true; }
            else if (itemChoice == 2) { iName = "Healing Salve"; cost = 100; isPrio = true; }
            else if (itemChoice == 3) { iName = "Observer Ward"; cost = 0; isPrio = true; }
            else if (itemChoice == 4) { iName = "Power Treads"; cost = 1400; isPrio = false; }
            else if (itemChoice == 5) { iName = "Blink Dagger"; cost = 2250; isPrio = false; }
            else if (itemChoice == 6) { iName = "Black King Bar"; cost = 4050; isPrio = false; }
            else if (itemChoice == 7) { iName = "Aghanim's Scepter"; cost = 4200; isPrio = false; }
            else if (itemChoice == 8) { iName = "Divine Rapier"; cost = 5600; isPrio = false; }
            else {
                std::cout << "Pilihan item tidak valid!\n";
                break;
            }

            std::cout << "\nPilih Lokasi Tujuan Pengiriman di Peta:\n";
            MapVertexNode* vn = engine.mapGraph.headVertex;
            while (vn != nullptr) {
                std::cout << "  " << vn->id << ". " << vn->name << "\n";
                vn = vn->nextVertex;
            }
            std::cout << "Pilih ID Titik Tujuan (atau 0 untuk lokasi hero saat ini): ";
            int targetNodeId;
            if (!readIntInput(targetNodeId)) {
                std::cout << "Input titik tujuan tidak valid!\n";
                break;
            }

            std::string msg;
            engine.beliItemDanPesanKurir(hId, iName, cost, isPrio, targetNodeId, msg);
            std::cout << "\n" << msg << "\n";
            break;
        }
        case 2: {
            std::cout << "\nMasukkan Order ID yang ingin dibatalkan: ";
            int oId;
            if (!readIntInput(oId)) {
                std::cout << "Input Order ID tidak valid!\n";
                break;
            }
            std::string msg;
            engine.batalkanPesanan(oId, msg);
            std::cout << "\n" << msg << "\n";
            break;
        }
        case 3: {
            std::cout << "\n--- Kurir Mengantar Item via Algoritma DIJKSTRA ---\n";
            int path[50], pathLen = 0, totalDist = 0, vis[50], visLen = 0;
            std::string msg;
            bool ok = engine.prosesPengirimanKurir(msg, path, pathLen, totalDist, vis, visLen);
            std::cout << msg << "\n";
            if (ok) {
                std::cout << "Total Bobot Jarak Tempuh: " << totalDist << " meter\n";
                std::cout << "Urutan Eksplorasi Dijkstra: ";
                for (int i = 0; i < visLen; i++) {
                    MapVertexNode* vn = findVertex(engine.mapGraph, vis[i]);
                    if (vn) std::cout << vn->name << (i < visLen - 1 ? " -> " : "");
                }
                std::cout << "\n";
            }
            break;
        }
        case 4: {
            std::cout << "\n--- Antrean Kurir (" << getCourierQueueCount(engine.deliveryQueue) << " item) ---\n";
            DeliveryQueueNode* qCurr = engine.deliveryQueue.front;
            int idx = 1;
            while (qCurr != nullptr) {
                std::cout << "  " << idx++ << ". #" << qCurr->data.orderId << " " 
                          << qCurr->data.heroName << " - " << qCurr->data.itemName 
                          << " (" << qCurr->data.itemCost << "g)";
                if (qCurr->data.isPriority) std::cout << " [URGENT]";
                std::cout << "\n";
                qCurr = qCurr->next;
            }
            if (engine.deliveryQueue.front == nullptr) std::cout << "  (Antrean kosong)\n";
            break;
        }
        case 5: {
            std::cout << "\n--- Cari Rute Pengiriman: Dijkstra vs BFS ---\n";
            std::cout << "ID Titik Awal (misal 1: Radiant Fountain): ";
            int sId, tId;
            if (!readIntInput(sId)) {
                std::cout << "Input titik awal tidak valid!\n";
                break;
            }
            std::cout << "ID Titik Tujuan (misal 5: River Mid): ";
            if (!readIntInput(tId)) {
                std::cout << "Input titik tujuan tidak valid!\n";
                break;
            }

            int path[50], pathLen = 0, totalDist = 0, vis[50], visLen = 0;
            bool foundDijkstra = engine.cariRuteDijkstra(sId, tId, path, pathLen, totalDist, vis, visLen);
            if (foundDijkstra) {
                std::cout << "\n[1. Dijkstra - Weighted Shortest Path]: ";
                for (int i = 0; i < pathLen; i++) {
                    MapVertexNode* vn = findVertex(engine.mapGraph, path[i]);
                    if (vn) std::cout << "[" << vn->name << "]" << (i < pathLen - 1 ? " -> " : "");
                }
                std::cout << "\n  Total Bobot Jarak : " << totalDist << " meter (" << (pathLen - 1) << " hop)\n";
                int estSec = (engine.courier.speed > 0) ? (totalDist / engine.courier.speed) : 0;
                if (engine.courier.speed > 0 && (totalDist % engine.courier.speed) != 0) estSec += 1;
                std::cout << "  Estimasi Terbang  : " << estSec << " detik (Speed " << engine.courier.speed << "m/s)\n";
                std::cout << "  Urutan Eksplorasi : ";
                for (int i = 0; i < visLen; i++) {
                    MapVertexNode* vn = findVertex(engine.mapGraph, vis[i]);
                    if (vn) std::cout << vn->name << (i < visLen - 1 ? ", " : "");
                }
                std::cout << "\n";
            } else {
                std::cout << "\n[Dijkstra] Rute tidak ditemukan!\n";
            }

            int bfsPath[50], bfsPathLen = 0, bfsVis[50], bfsVisLen = 0;
            bool foundBfs = engine.cariRuteBFS(sId, tId, bfsPath, bfsPathLen, bfsVis, bfsVisLen);
            if (foundBfs) {
                std::cout << "\n[2. BFS - Unweighted Fewest Hops]: ";
                for (int i = 0; i < bfsPathLen; i++) {
                    MapVertexNode* vn = findVertex(engine.mapGraph, bfsPath[i]);
                    if (vn) std::cout << "[" << vn->name << "]" << (i < bfsPathLen - 1 ? " -> " : "");
                }
                std::cout << "\n  Jumlah Hop        : " << (bfsPathLen - 1) << " lompatan (" << bfsPathLen << " titik)\n";
                std::cout << "  Urutan Eksplorasi : ";
                for (int i = 0; i < bfsVisLen; i++) {
                    MapVertexNode* vn = findVertex(engine.mapGraph, bfsVis[i]);
                    if (vn) std::cout << vn->name << (i < bfsVisLen - 1 ? ", " : "");
                }
                std::cout << "\n";
            } else {
                std::cout << "\n[BFS] Rute tidak ditemukan!\n";
            }
            break;
        }
        case 6: {
            std::cout << "\n--- Riwayat Pengiriman Kurir (" << engine.historyCount << " item) ---\n";
            for (int i = engine.historyCount - 1; i >= 0; i--) {
                std::cout << "  #" << engine.history[i].orderId << " [" << engine.history[i].deliveredAt << "] "
                          << engine.history[i].itemName << " -> " << engine.history[i].heroName 
                          << " (Jarak: " << engine.history[i].totalDistance << "m)\n"
                          << "    Jalur: " << engine.history[i].routeString << "\n";
            }
            if (engine.historyCount == 0) std::cout << "  (Belum ada pengiriman selesai)\n";
            break;
        }
        case 7: {
            int p[50], pLen = 0;
            std::string msg;
            engine.kembalikanKurirKeBase(msg, p, pLen);
            std::cout << "\n" << msg << "\n";
            break;
        }
        case 8: {
            engine.tickSecond(30);
            std::cout << "\n[Tick] Waktu pertandingan maju 30 detik. +50 passive gold.\n";
            break;
        }
        case 9: {
            bool ok = db.saveMatchState(engine);
            std::cout << (ok ? "\n[Database] Berhasil disimpan!\n" : "\n[Database] Gagal simpan!\n");
            break;
        }
        case 10: {
            bool ok = db.loadMatchState(engine);
            std::cout << (ok ? "\n[Database] Berhasil dimuat!\n" : "\n[Database] Gagal muat!\n");
            break;
        }
        case 0:
            std::cout << "\nKeluar dari konsol DOTA 2.\n";
            break;
        default:
            std::cout << "\nPilihan tidak valid!\n";
            break;
        }
    }
}

int main(int argc, char* argv[]) {
    srand(static_cast<unsigned int>(time(nullptr)));

    DotaEngine engine;
    DotaDatabase db("dota_save.db");

    // Jika argumen adalah -c atau --console, buka menu konsol terminal
    if (argc > 1 && (std::string(argv[1]) == "-c" || std::string(argv[1]) == "--console")) {
        runDotaConsoleMode(engine, db);
        return 0;
    }

    // Default: Jalankan Web Backend HTTP Server
    int port = 8080;
    std::cout << "\nMenjalankan Web Server DOTA 2 Courier Simulator...\n";

    // Buka browser secara otomatis
    ShellExecute(nullptr, "open", "http://localhost:8080", nullptr, nullptr, SW_SHOWNORMAL);

    DotaHttpServer server(port, engine, db, "web");
    server.start();

    return 0;
}
