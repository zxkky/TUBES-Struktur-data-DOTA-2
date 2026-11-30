#include "HttpServer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <map>

DotaHttpServer::DotaHttpServer(int portNum, DotaEngine& eng, DotaDatabase& database, const std::string& publicDir)
    : port(portNum), listenSocket(INVALID_SOCKET), isRunning(false), engine(eng), db(database), webDir(publicDir) {}

DotaHttpServer::~DotaHttpServer() {
    stop();
}

static std::string urlDecode(const std::string& src) {
    std::string ret;
    char ch;
    int i, ii;
    for (i = 0; i < (int)src.length(); i++) {
        if (src[i] == '%') {
            sscanf(src.substr(i + 1, 2).c_str(), "%x", &ii);
            ch = static_cast<char>(ii);
            ret += ch;
            i = i + 2;
        } else if (src[i] == '+') {
            ret += ' ';
        } else {
            ret += src[i];
        }
    }
    return ret;
}

static std::map<std::string, std::string> parseQueryString(const std::string& query) {
    std::map<std::string, std::string> params;
    std::istringstream ss(query);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = urlDecode(pair.substr(0, eq));
            std::string val = urlDecode(pair.substr(eq + 1));
            params[key] = val;
        }
    }
    return params;
}

void DotaHttpServer::sendResponse(SOCKET clientSocket, const std::string& status, const std::string& contentType, const std::string& body) {
    std::stringstream response;
    response << "HTTP/1.1 " << status << "\r\n";
    response << "Content-Type: " << contentType << "; charset=utf-8\r\n";
    response << "Content-Length: " << body.length() << "\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    response << "Connection: close\r\n\r\n";
    response << body;

    std::string resStr = response.str();
    send(clientSocket, resStr.c_str(), static_cast<int>(resStr.length()), 0);
}

void DotaHttpServer::sendFile(SOCKET clientSocket, const std::string& relativePath, const std::string& contentType) {
    std::string fullPath = webDir + "/" + relativePath;
    std::ifstream file(fullPath.c_str(), std::ios::binary);

    if (!file.is_open()) {
        sendResponse(clientSocket, "404 Not Found", "text/plain", "404 Not Found: " + relativePath);
        return;
    }

    std::ostringstream ss;
    ss << file.rdbuf();
    sendResponse(clientSocket, "200 OK", contentType, ss.str());
}

void DotaHttpServer::handleClient(SOCKET clientSocket) {
    char buffer[4096];
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (bytesReceived <= 0) {
        closesocket(clientSocket);
        return;
    }

    buffer[bytesReceived] = '\0';
    std::string request(buffer);

    // Parsing Request Line: METHOD PATH HTTP/1.1
    std::istringstream reqStream(request);
    std::string method, fullUri, proto;
    reqStream >> method >> fullUri >> proto;

    if (method == "OPTIONS") {
        sendResponse(clientSocket, "200 OK", "text/plain", "");
        closesocket(clientSocket);
        return;
    }

    // Pisahkan path dan query string
    std::string path = fullUri;
    std::string queryString = "";
    size_t qPos = fullUri.find('?');
    if (qPos != std::string::npos) {
        path = fullUri.substr(0, qPos);
        queryString = fullUri.substr(qPos + 1);
    }

    // Jika POST, cek apakah parameter ada di body
    if (method == "POST" && queryString.empty()) {
        size_t bodyPos = request.find("\r\n\r\n");
        if (bodyPos != std::string::npos) {
            queryString = request.substr(bodyPos + 4);
        }
    }
    std::map<std::string, std::string> params = parseQueryString(queryString);

    // ==========================================
    // ROUTING REST API
    // ==========================================
    if (path == "/api/state") {
        sendResponse(clientSocket, "200 OK", "application/json", engine.getStateAsJson());
    }
    else if (path == "/api/order" && method == "POST") {
        int heroId = std::stoi(params["heroId"].empty() ? "1" : params["heroId"]);
        std::string item = params["item"].empty() ? "Bottle" : params["item"];
        int cost = std::stoi(params["cost"].empty() ? "675" : params["cost"]);
        bool isPrio = (params["priority"] == "1" || params["priority"] == "true");
        int targetNodeId = std::stoi(params["targetNodeId"].empty() ? "0" : params["targetNodeId"]);

        std::string msg;
        bool ok = engine.beliItemDanPesanKurir(heroId, item, cost, isPrio, targetNodeId, msg);
        std::stringstream json;
        json << "{\"success\": " << (ok ? "true" : "false") << ", \"message\": \"" << msg << "\"}";
        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else if (path == "/api/move-hero" && method == "POST") {
        int heroId = std::stoi(params["heroId"].empty() ? "1" : params["heroId"]);
        int nodeId = std::stoi(params["nodeId"].empty() ? "1" : params["nodeId"]);

        std::string msg;
        bool ok = engine.pindahkanHero(heroId, nodeId, msg);
        std::stringstream json;
        json << "{\"success\": " << (ok ? "true" : "false") << ", \"message\": \"" << msg << "\"}";
        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else if (path == "/api/cancel" && method == "POST") {
        int orderId = std::stoi(params["orderId"].empty() ? "0" : params["orderId"]);
        std::string msg;
        bool ok = engine.batalkanPesanan(orderId, msg);
        std::stringstream json;
        json << "{\"success\": " << (ok ? "true" : "false") << ", \"message\": \"" << msg << "\"}";
        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else if (path == "/api/deliver" && method == "POST") {
        int pathNodes[50];
        int pathLen = 0;
        int totalDistance = 0;
        int visitedNodes[50];
        int visitedLen = 0;
        std::string msg;

        bool ok = engine.prosesPengirimanKurir(msg, pathNodes, pathLen, totalDistance, visitedNodes, visitedLen);

        std::stringstream json;
        json << "{\n";
        json << "  \"success\": " << (ok ? "true" : "false") << ",\n";
        json << "  \"message\": \"" << msg << "\",\n";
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
        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else if (path == "/api/return" && method == "POST") {
        int pathNodes[50];
        int pathLen = 0;
        std::string msg;
        bool ok = engine.kembalikanKurirKeBase(msg, pathNodes, pathLen);

        std::stringstream json;
        json << "{\"success\": " << (ok ? "true" : "false") << ", \"message\": \"" << msg << "\"}";
        sendResponse(clientSocket, "200 OK", "application/json", json.str());
    }
    else if (path == "/api/dijkstra") {
        int startId = std::stoi(params["start"].empty() ? "1" : params["start"]);
        int targetId = std::stoi(params["target"].empty() ? "5" : params["target"]);
        sendResponse(clientSocket, "200 OK", "application/json", engine.getDijkstraRouteAsJson(startId, targetId));
    }
    else if (path == "/api/bfs") {
        int startId = std::stoi(params["start"].empty() ? "1" : params["start"]);
        int targetId = std::stoi(params["target"].empty() ? "5" : params["target"]);
        sendResponse(clientSocket, "200 OK", "application/json", engine.getBfsRouteAsJson(startId, targetId));
    }
    else if (path == "/api/tick" && method == "POST") {
        engine.tickSecond(30);
        sendResponse(clientSocket, "200 OK", "application/json", "{\"success\": true, \"time\": \"" + engine.getFormattedTime() + "\"}");
    }
    else if (path == "/api/save" && method == "POST") {
        bool ok = db.saveMatchState(engine);
        sendResponse(clientSocket, "200 OK", "application/json", "{\"success\": " + std::string(ok ? "true" : "false") + "}");
    }
    else if (path == "/api/load" && method == "POST") {
        bool ok = db.loadMatchState(engine);
        sendResponse(clientSocket, "200 OK", "application/json", "{\"success\": " + std::string(ok ? "true" : "false") + "}");
    }
    // ==========================================
    // STATIC FILE SERVING
    // ==========================================
    else if (path == "/" || path == "/index.html") {
        sendFile(clientSocket, "index.html", "text/html");
    }
    else if (path == "/style.css") {
        sendFile(clientSocket, "style.css", "text/css");
    }
    else if (path == "/app.js") {
        sendFile(clientSocket, "app.js", "application/javascript");
    }
    else if (path.rfind("/Image/", 0) == 0 && path.find("..") == std::string::npos) {
        // Aset gambar (minimap) dari folder web/Image
        std::string mime = "application/octet-stream";
        size_t dot = path.find_last_of('.');
        if (dot != std::string::npos) {
            std::string ext = path.substr(dot);
            if (ext == ".png") mime = "image/png";
            else if (ext == ".jpg" || ext == ".jpeg") mime = "image/jpeg";
            else if (ext == ".webp") mime = "image/webp";
            else if (ext == ".svg") mime = "image/svg+xml";
        }
        sendFile(clientSocket, path.substr(1), mime);
    }
    else {
        sendResponse(clientSocket, "404 Not Found", "text/plain", "Endpoint Not Found");
    }

    closesocket(clientSocket);
}

bool DotaHttpServer::start() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup gagal\n";
        return false;
    }

    listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket == INVALID_SOCKET) {
        WSACleanup();
        return false;
    }

    BOOL reuseOpt = TRUE;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuseOpt, sizeof(reuseOpt));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverAddr.sin_port = htons(port);

    int maxAttempts = 5;
    bool bound = false;
    for (int i = 0; i < maxAttempts; i++) {
        serverAddr.sin_port = htons(port);
        if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) != SOCKET_ERROR) {
            bound = true;
            break;
        }
        std::cerr << "Port " << port << " tidak dapat di-bind, mencoba port " << (port + 1) << "...\n";
        port++;
    }

    if (!bound) {
        std::cerr << "Bind gagal pada semua percobaan port.\n";
        closesocket(listenSocket);
        WSACleanup();
        return false;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(listenSocket);
        WSACleanup();
        return false;
    }

    isRunning = true;
    std::cout << "========================================================\n";
    std::cout << "  DOTA 2 COURIER HTTP SERVER AKTIF!                     \n";
    std::cout << "  Buka browser Anda di: http://localhost:" << port << "\n";
    std::cout << "========================================================\n";

    while (isRunning) {
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
        if (clientSocket != INVALID_SOCKET) {
            std::thread(&DotaHttpServer::handleClient, this, clientSocket).detach();
        }
    }

    return true;
}

void DotaHttpServer::stop() {
    if (isRunning) {
        isRunning = false;
        if (listenSocket != INVALID_SOCKET) {
            closesocket(listenSocket);
            listenSocket = INVALID_SOCKET;
        }
        WSACleanup();
    }
}