#include "Database.h"
#include <sstream>
#include <iostream>

DotaDatabase::DotaDatabase(const std::string& filename)
    : db(nullptr), dbName(filename) {}

DotaDatabase::~DotaDatabase() {
    close();
}

bool DotaDatabase::open() {
    if (sqlite3_open(dbName.c_str(), &db) != SQLITE_OK) {
        return false;
    }
    return initTables();
}

void DotaDatabase::close() {
    if (db != nullptr) {
        sqlite3_close(db);
        db = nullptr;
    }
}

bool DotaDatabase::initTables() {
    if (db == nullptr) return false;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS match_state ("
        "  id INTEGER PRIMARY KEY CHECK (id = 1),"
        "  match_time INTEGER,"
        "  total_deliveries INTEGER,"
        "  courier_node_id INTEGER"
        ");"
        "CREATE TABLE IF NOT EXISTS hero_records ("
        "  hero_id INTEGER PRIMARY KEY,"
        "  gold INTEGER,"
        "  items_received INTEGER"
        ");"
        "CREATE TABLE IF NOT EXISTS courier_queue_save ("
        "  order_id INTEGER PRIMARY KEY,"
        "  hero_id INTEGER,"
        "  hero_name TEXT,"
        "  item_name TEXT,"
        "  item_cost INTEGER,"
        "  is_priority INTEGER"
        ");";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool DotaDatabase::saveMatchState(const DotaEngine& engine) {
    if (db == nullptr && !open()) return false;

    // 1. Save match_state
    std::stringstream ss;
    ss << "INSERT OR REPLACE INTO match_state (id, match_time, total_deliveries, courier_node_id) VALUES ("
       << "1, " << engine.matchTimeSec << ", " << engine.totalDeliveries << ", "
       << engine.courier.currentNodeId << ");";
    sqlite3_exec(db, ss.str().c_str(), nullptr, nullptr, nullptr);

    // 2. Save heroes gold
    for (int i = 0; i < 5; i++) {
        std::stringstream ssH;
        ssH << "INSERT OR REPLACE INTO hero_records (hero_id, gold, items_received) VALUES ("
            << engine.heroes[i].id << ", " << engine.heroes[i].gold << ", "
            << engine.heroes[i].itemsReceived << ");";
        sqlite3_exec(db, ssH.str().c_str(), nullptr, nullptr, nullptr);
    }

    // 3. Save queue
    sqlite3_exec(db, "DELETE FROM courier_queue_save;", nullptr, nullptr, nullptr);
    DeliveryQueueNode* curr = engine.deliveryQueue.front;
    while (curr != nullptr) {
        std::stringstream ssQ;
        ssQ << "INSERT INTO courier_queue_save (order_id, hero_id, hero_name, item_name, item_cost, is_priority) VALUES ("
            << curr->data.orderId << ", "
            << curr->data.heroId << ", '"
            << curr->data.heroName << "', '"
            << curr->data.itemName << "', "
            << curr->data.itemCost << ", "
            << (curr->data.isPriority ? 1 : 0) << ");";
        sqlite3_exec(db, ssQ.str().c_str(), nullptr, nullptr, nullptr);
        curr = curr->next;
    }

    return true;
}

bool DotaDatabase::loadMatchState(DotaEngine& engine) {
    if (db == nullptr && !open()) return false;

    // 1. Load match_state
    const char* sqlMatch = "SELECT match_time, total_deliveries, courier_node_id FROM match_state WHERE id = 1;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sqlMatch, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            engine.matchTimeSec = sqlite3_column_int(stmt, 0);
            engine.totalDeliveries = sqlite3_column_int(stmt, 1);
            engine.courier.currentNodeId = sqlite3_column_int(stmt, 2);
        }
        sqlite3_finalize(stmt);
    }

    // 2. Load hero gold
    for (int i = 0; i < 5; i++) {
        std::stringstream ssH;
        ssH << "SELECT gold, items_received FROM hero_records WHERE hero_id = " << engine.heroes[i].id << ";";
        if (sqlite3_prepare_v2(db, ssH.str().c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                engine.heroes[i].gold = sqlite3_column_int(stmt, 0);
                engine.heroes[i].itemsReceived = sqlite3_column_int(stmt, 1);
            }
            sqlite3_finalize(stmt);
        }
    }

    // 3. Load Queue
    clearCourierQueue(engine.deliveryQueue);
    const char* sqlQ = "SELECT order_id, hero_id, hero_name, item_name, item_cost, is_priority FROM courier_queue_save ORDER BY order_id ASC;";
    if (sqlite3_prepare_v2(db, sqlQ, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DeliveryOrder ord;
            ord.orderId = sqlite3_column_int(stmt, 0);
            ord.heroId = sqlite3_column_int(stmt, 1);
            ord.heroName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            ord.itemName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            ord.itemCost = sqlite3_column_int(stmt, 4);
            ord.isPriority = (sqlite3_column_int(stmt, 5) == 1);
            Hero* h = engine.findHero(ord.heroId);
            ord.heroLocationNodeId = (h != nullptr) ? h->locationNodeId : 1;

            if (ord.isPriority) {
                enqueuePriorityDelivery(engine.deliveryQueue, ord);
            } else {
                enqueueDelivery(engine.deliveryQueue, ord);
            }
        }
        sqlite3_finalize(stmt);
    }

    return true;
}
