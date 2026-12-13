#include "DotaEngine.h"
#include <sstream>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

static DotaEngine g_engine;
static std::string g_lastJsonResult;

extern "C" {

EMSCRIPTEN_KEEPALIVE
const char* wasm_get_state_json() {
    g_lastJsonResult = g_engine.getStateAsJson();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_order_item(int heroId, const char* itemName, int cost, int isPriority, int targetNodeId) {
    std::string item = itemName ? itemName : "Bottle";
    std::string msg;
    bool ok = g_engine.beliItemDanPesanKurir(heroId, item, cost, isPriority != 0, targetNodeId, msg);
    std::stringstream json;
    json << "{\"success\": " << (ok ? "true" : "false")
         << ", \"message\": \"" << DotaEngine::escapeJson(msg) << "\"}";
    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_move_hero(int heroId, int targetNodeId) {
    std::string msg;
    bool ok = g_engine.pindahkanHero(heroId, targetNodeId, msg);
    std::stringstream json;
    json << "{\"success\": " << (ok ? "true" : "false")
         << ", \"message\": \"" << DotaEngine::escapeJson(msg) << "\"}";
    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_cancel_order(int orderId) {
    std::string msg;
    bool ok = g_engine.batalkanPesanan(orderId, msg);
    std::stringstream json;
    json << "{\"success\": " << (ok ? "true" : "false")
         << ", \"message\": \"" << DotaEngine::escapeJson(msg) << "\"}";
    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_deliver_next() {
    int pathNodes[50];
    int pathLen = 0;
    int totalDistance = 0;
    int visitedNodes[50];
    int visitedLen = 0;
    std::string msg;

    bool ok = g_engine.prosesPengirimanKurir(msg, pathNodes, pathLen, totalDistance, visitedNodes, visitedLen);

    std::stringstream json;
    json << "{\n";
    json << "  \"success\": " << (ok ? "true" : "false") << ",\n";
    json << "  \"message\": \"" << DotaEngine::escapeJson(msg) << "\",\n";
    json << "  \"totalDistance\": " << totalDistance << ",\n";
    json << "  \"path\": [";
    for (int i = 0; i < pathLen; i++) {
        json << pathNodes[i] << (i < pathLen - 1 ? ", " : "");
    }
    json << "],\n";
    json << "  \"visited\": [";
    for (int i = 0; i < visitedLen; i++) {
        json << visitedNodes[i] << (i < visitedLen - 1 ? ", " : "");
    }
    json << "]\n";
    json << "}";

    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_return_to_base() {
    int pathNodes[50];
    int pathLen = 0;
    std::string msg;
    bool ok = g_engine.kembalikanKurirKeBase(msg, pathNodes, pathLen);

    std::stringstream json;
    json << "{\n";
    json << "  \"success\": " << (ok ? "true" : "false") << ",\n";
    json << "  \"message\": \"" << DotaEngine::escapeJson(msg) << "\",\n";
    json << "  \"path\": [";
    for (int i = 0; i < pathLen; i++) {
        json << pathNodes[i] << (i < pathLen - 1 ? ", " : "");
    }
    json << "]\n";
    json << "}";

    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_dijkstra(int startId, int targetId) {
    g_lastJsonResult = g_engine.getDijkstraRouteAsJson(startId, targetId);
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_bfs(int startId, int targetId) {
    g_lastJsonResult = g_engine.getBfsRouteAsJson(startId, targetId);
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
const char* wasm_tick(int seconds) {
    g_engine.tickSecond(seconds);
    std::stringstream json;
    json << "{\"success\": true, \"time\": \"" << DotaEngine::escapeJson(g_engine.getFormattedTime()) << "\"}";
    g_lastJsonResult = json.str();
    return g_lastJsonResult.c_str();
}

EMSCRIPTEN_KEEPALIVE
void wasm_reset_state() {
    g_engine.resetMatchState();
}

EMSCRIPTEN_KEEPALIVE
void wasm_set_match_meta(int matchTimeSec, int totalDeliveries, int nextOrderId, int courierNodeId, int courierState, int courierSpeed) {
    g_engine.setMatchMeta(matchTimeSec, totalDeliveries, nextOrderId, courierNodeId, courierState, courierSpeed);
}

EMSCRIPTEN_KEEPALIVE
void wasm_set_hero_state(int heroId, int gold, int itemsReceived, int locationNodeId) {
    g_engine.setHeroState(heroId, gold, itemsReceived, locationNodeId);
}

EMSCRIPTEN_KEEPALIVE
void wasm_append_saved_order(int orderId, int heroId, const char* heroName, const char* itemName, int itemCost, int isPriority, int targetNodeId, const char* timestamp) {
    g_engine.appendSavedOrder(
        orderId,
        heroId,
        heroName ? heroName : "",
        itemName ? itemName : "",
        itemCost,
        isPriority != 0,
        targetNodeId,
        timestamp ? timestamp : ""
    );
}

EMSCRIPTEN_KEEPALIVE
void wasm_append_saved_history(int orderId, const char* heroName, const char* itemName, int itemCost, const char* deliveredAt, const char* routeString, int totalDistance) {
    g_engine.appendSavedHistory(
        orderId,
        heroName ? heroName : "",
        itemName ? itemName : "",
        itemCost,
        deliveredAt ? deliveredAt : "",
        routeString ? routeString : "",
        totalDistance
    );
}

}
