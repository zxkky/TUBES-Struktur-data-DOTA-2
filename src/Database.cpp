#include "Database.h"
#include <sstream>
#include <iostream>
#include <algorithm>

static std::string safeColumnText(sqlite3_stmt* stmt, int col) {
    const unsigned char* txt = sqlite3_column_text(stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : "";
}

static bool hasColumn(sqlite3* db, const char* tableName, const char* colName) {
    std::string sql = std::string("PRAGMA table_info(") + tableName + ");";
    sqlite3_stmt* stmt = nullptr;
    bool found = false;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            if (safeColumnText(stmt, 1) == colName) {
                found = true;
                break;
            }
        }
        sqlite3_finalize(stmt);
    }
    return found;
}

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
        "  courier_node_id INTEGER,"
        "  next_order_id INTEGER DEFAULT 501,"
        "  courier_state INTEGER DEFAULT 0"
        ");"
        "CREATE TABLE IF NOT EXISTS hero_records ("
        "  hero_id INTEGER PRIMARY KEY,"
        "  gold INTEGER,"
        "  items_received INTEGER,"
        "  location_node_id INTEGER DEFAULT 1"
        ");"
        "CREATE TABLE IF NOT EXISTS courier_queue_save ("
        "  order_id INTEGER PRIMARY KEY,"
        "  hero_id INTEGER,"
        "  hero_name TEXT,"
        "  item_name TEXT,"
        "  item_cost INTEGER,"
        "  is_priority INTEGER,"
        "  target_node_id INTEGER DEFAULT 1,"
        "  timestamp TEXT DEFAULT '',"
        "  queue_pos INTEGER DEFAULT 0"
        ");"
        "CREATE TABLE IF NOT EXISTS delivery_history_save ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  order_id INTEGER,"
        "  hero_name TEXT,"
        "  item_name TEXT,"
        "  item_cost INTEGER,"
        "  delivered_at TEXT,"
        "  route_string TEXT,"
        "  total_distance INTEGER"
        ");";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        sqlite3_free(errMsg);
        return false;
    }

    // Migrasi kolom untuk database lama agar tetap kompatibel
    if (!hasColumn(db, "match_state", "next_order_id")) {
        sqlite3_exec(db, "ALTER TABLE match_state ADD COLUMN next_order_id INTEGER DEFAULT 501;", nullptr, nullptr, nullptr);
    }
    if (!hasColumn(db, "match_state", "courier_state")) {
        sqlite3_exec(db, "ALTER TABLE match_state ADD COLUMN courier_state INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
    }
    if (!hasColumn(db, "hero_records", "location_node_id")) {
        sqlite3_exec(db, "ALTER TABLE hero_records ADD COLUMN location_node_id INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
    }
    if (!hasColumn(db, "courier_queue_save", "target_node_id")) {
        sqlite3_exec(db, "ALTER TABLE courier_queue_save ADD COLUMN target_node_id INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
    }
    if (!hasColumn(db, "courier_queue_save", "timestamp")) {
        sqlite3_exec(db, "ALTER TABLE courier_queue_save ADD COLUMN timestamp TEXT DEFAULT '';", nullptr, nullptr, nullptr);
    }
    if (!hasColumn(db, "courier_queue_save", "queue_pos")) {
        sqlite3_exec(db, "ALTER TABLE courier_queue_save ADD COLUMN queue_pos INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
    }

    return true;
}

bool DotaDatabase::saveMatchState(const DotaEngine& engine) {
    if (db == nullptr && !open()) return false;
    if (!initTables()) return false;

    if (sqlite3_exec(db, "BEGIN IMMEDIATE TRANSACTION;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        return false;
    }

    bool ok = true;
    sqlite3_stmt* stmt = nullptr;

    // 1. Save match_state
    const char* sqlMatch =
        "INSERT OR REPLACE INTO match_state (id, match_time, total_deliveries, courier_node_id, next_order_id, courier_state) "
        "VALUES (1, ?, ?, ?, ?, ?);";
    if (sqlite3_prepare_v2(db, sqlMatch, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, engine.matchTimeSec);
        sqlite3_bind_int(stmt, 2, engine.totalDeliveries);
        sqlite3_bind_int(stmt, 3, engine.courier.currentNodeId);
        sqlite3_bind_int(stmt, 4, engine.nextOrderId);
        sqlite3_bind_int(stmt, 5, static_cast<int>(engine.courier.state));
        if (sqlite3_step(stmt) != SQLITE_DONE) ok = false;
        sqlite3_finalize(stmt);
    } else {
        ok = false;
    }

    // 2. Save heroes
    if (ok) {
        const char* sqlHero =
            "INSERT OR REPLACE INTO hero_records (hero_id, gold, items_received, location_node_id) VALUES (?, ?, ?, ?);";
        if (sqlite3_prepare_v2(db, sqlHero, -1, &stmt, nullptr) == SQLITE_OK) {
            for (int i = 0; i < 5; i++) {
                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
                sqlite3_bind_int(stmt, 1, engine.heroes[i].id);
                sqlite3_bind_int(stmt, 2, engine.heroes[i].gold);
                sqlite3_bind_int(stmt, 3, engine.heroes[i].itemsReceived);
                sqlite3_bind_int(stmt, 4, engine.heroes[i].locationNodeId);
                if (sqlite3_step(stmt) != SQLITE_DONE) {
                    ok = false;
                    break;
                }
            }
            sqlite3_finalize(stmt);
        } else {
            ok = false;
        }
    }

    // 3. Save queue
    if (ok && sqlite3_exec(db, "DELETE FROM courier_queue_save;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        ok = false;
    }
    if (ok) {
        const char* sqlQueue =
            "INSERT INTO courier_queue_save (order_id, hero_id, hero_name, item_name, item_cost, is_priority, target_node_id, timestamp, queue_pos) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
        if (sqlite3_prepare_v2(db, sqlQueue, -1, &stmt, nullptr) == SQLITE_OK) {
            DeliveryQueueNode* curr = engine.deliveryQueue.front;
            int pos = 0;
            while (curr != nullptr) {
                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
                sqlite3_bind_int(stmt, 1, curr->data.orderId);
                sqlite3_bind_int(stmt, 2, curr->data.heroId);
                sqlite3_bind_text(stmt, 3, curr->data.heroName.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 4, curr->data.itemName.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmt, 5, curr->data.itemCost);
                sqlite3_bind_int(stmt, 6, curr->data.isPriority ? 1 : 0);
                sqlite3_bind_int(stmt, 7, curr->data.heroLocationNodeId);
                sqlite3_bind_text(stmt, 8, curr->data.timestamp.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmt, 9, pos++);
                if (sqlite3_step(stmt) != SQLITE_DONE) {
                    ok = false;
                    break;
                }
                curr = curr->next;
            }
            sqlite3_finalize(stmt);
        } else {
            ok = false;
        }
    }

    // 4. Save delivery history
    if (ok && sqlite3_exec(db, "DELETE FROM delivery_history_save;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        ok = false;
    }
    if (ok) {
        const char* sqlHist =
            "INSERT INTO delivery_history_save (order_id, hero_name, item_name, item_cost, delivered_at, route_string, total_distance) "
            "VALUES (?, ?, ?, ?, ?, ?, ?);";
        if (sqlite3_prepare_v2(db, sqlHist, -1, &stmt, nullptr) == SQLITE_OK) {
            for (int i = 0; i < engine.historyCount; i++) {
                sqlite3_reset(stmt);
                sqlite3_clear_bindings(stmt);
                sqlite3_bind_int(stmt, 1, engine.history[i].orderId);
                sqlite3_bind_text(stmt, 2, engine.history[i].heroName.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 3, engine.history[i].itemName.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmt, 4, engine.history[i].itemCost);
                sqlite3_bind_text(stmt, 5, engine.history[i].deliveredAt.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 6, engine.history[i].routeString.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmt, 7, engine.history[i].totalDistance);
                if (sqlite3_step(stmt) != SQLITE_DONE) {
                    ok = false;
                    break;
                }
            }
            sqlite3_finalize(stmt);
        } else {
            ok = false;
        }
    }

    if (ok) {
        sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr);
    } else {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
    }

    return ok;
}

bool DotaDatabase::loadMatchState(DotaEngine& engine) {
    if (db == nullptr && !open()) return false;
    if (!initTables()) return false;

    // 1. Load match_state
    const char* sqlMatch = "SELECT match_time, total_deliveries, courier_node_id, next_order_id, courier_state FROM match_state WHERE id = 1;";
    sqlite3_stmt* stmt = nullptr;
    bool hasMatchRow = false;
    if (sqlite3_prepare_v2(db, sqlMatch, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            hasMatchRow = true;
            engine.matchTimeSec = sqlite3_column_int(stmt, 0);
            engine.totalDeliveries = sqlite3_column_int(stmt, 1);
            int cNode = sqlite3_column_int(stmt, 2);
            engine.courier.currentNodeId = (findVertex(engine.mapGraph, cNode) != nullptr) ? cNode : 1;
            int loadedNextId = sqlite3_column_int(stmt, 3);
            engine.nextOrderId = (loadedNextId > 0) ? loadedNextId : 501;
            int loadedState = sqlite3_column_int(stmt, 4);
            if (loadedState >= COURIER_IDLE_AT_BASE && loadedState <= COURIER_IDLE_AT_FIELD) {
                engine.courier.state = static_cast<CourierState>(loadedState);
            } else {
                engine.courier.state = (engine.courier.currentNodeId == 1) ? COURIER_IDLE_AT_BASE : COURIER_IDLE_AT_FIELD;
            }
        }
        sqlite3_finalize(stmt);
    }

    if (!hasMatchRow) return false;

    // 2. Load heroes
    const char* sqlHero = "SELECT gold, items_received, location_node_id FROM hero_records WHERE hero_id = ?;";
    if (sqlite3_prepare_v2(db, sqlHero, -1, &stmt, nullptr) == SQLITE_OK) {
        for (int i = 0; i < 5; i++) {
            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);
            sqlite3_bind_int(stmt, 1, engine.heroes[i].id);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                engine.heroes[i].gold = sqlite3_column_int(stmt, 0);
                engine.heroes[i].itemsReceived = sqlite3_column_int(stmt, 1);
                int locId = sqlite3_column_int(stmt, 2);
                if (locId > 0 && findVertex(engine.mapGraph, locId) != nullptr) {
                    engine.heroes[i].locationNodeId = locId;
                }
            }
        }
        sqlite3_finalize(stmt);
    }

    // 3. Load Queue
    clearCourierQueue(engine.deliveryQueue);
    const char* sqlQ =
        "SELECT order_id, hero_id, hero_name, item_name, item_cost, is_priority, target_node_id, timestamp "
        "FROM courier_queue_save ORDER BY queue_pos ASC, order_id ASC;";
    if (sqlite3_prepare_v2(db, sqlQ, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            DeliveryOrder ord;
            ord.orderId = sqlite3_column_int(stmt, 0);
            ord.heroId = sqlite3_column_int(stmt, 1);
            ord.heroName = safeColumnText(stmt, 2);
            ord.itemName = safeColumnText(stmt, 3);
            ord.itemCost = sqlite3_column_int(stmt, 4);
            ord.isPriority = (sqlite3_column_int(stmt, 5) == 1);
            int targetNode = sqlite3_column_int(stmt, 6);
            Hero* h = engine.findHero(ord.heroId);
            if (targetNode > 0 && findVertex(engine.mapGraph, targetNode) != nullptr) {
                ord.heroLocationNodeId = targetNode;
            } else {
                ord.heroLocationNodeId = (h != nullptr) ? h->locationNodeId : 1;
            }
            ord.timestamp = safeColumnText(stmt, 7);
            if (ord.timestamp.empty()) {
                ord.timestamp = engine.getFormattedTime();
            }

            engine.nextOrderId = std::max(engine.nextOrderId, ord.orderId + 1);

            if (ord.isPriority) {
                enqueuePriorityDelivery(engine.deliveryQueue, ord);
            } else {
                enqueueDelivery(engine.deliveryQueue, ord);
            }
        }
        sqlite3_finalize(stmt);
    }

    // 4. Load Delivery History
    engine.historyCount = 0;
    const char* sqlHist =
        "SELECT order_id, hero_name, item_name, item_cost, delivered_at, route_string, total_distance "
        "FROM delivery_history_save ORDER BY id ASC;";
    if (sqlite3_prepare_v2(db, sqlHist, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW && engine.historyCount < 100) {
            DeliveryHistoryItem& item = engine.history[engine.historyCount++];
            item.orderId = sqlite3_column_int(stmt, 0);
            item.heroName = safeColumnText(stmt, 1);
            item.itemName = safeColumnText(stmt, 2);
            item.itemCost = sqlite3_column_int(stmt, 3);
            item.deliveredAt = safeColumnText(stmt, 4);
            item.routeString = safeColumnText(stmt, 5);
            item.totalDistance = sqlite3_column_int(stmt, 6);
            engine.nextOrderId = std::max(engine.nextOrderId, item.orderId + 1);
        }
        sqlite3_finalize(stmt);
    }

    return true;
}
