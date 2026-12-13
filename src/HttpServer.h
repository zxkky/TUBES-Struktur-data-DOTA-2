#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <mutex>
#include <winsock2.h>
#include "DotaEngine.h"
#include "Database.h"

class DotaHttpServer {
private:
    int port;
    SOCKET listenSocket;
    bool isRunning;
    DotaEngine& engine;
    DotaDatabase& db;
    std::string webDir;
    std::mutex stateMutex;

    void handleClient(SOCKET clientSocket);
    void sendResponse(SOCKET clientSocket, const std::string& status, const std::string& contentType, const std::string& body);
    void sendFile(SOCKET clientSocket, const std::string& relativePath, const std::string& contentType);

public:
    DotaHttpServer(int portNum, DotaEngine& eng, DotaDatabase& database, const std::string& publicDir = "web");
    ~DotaHttpServer();

    bool start();
    void stop();
};

#endif // HTTP_SERVER_H
