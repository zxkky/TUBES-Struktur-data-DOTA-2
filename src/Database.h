#ifndef DOTA_DATABASE_H
#define DOTA_DATABASE_H

#include <string>
#include <sqlite3.h>
#include "DotaEngine.h"

class DotaDatabase {
private:
    sqlite3* db;
    std::string dbName;

public:
    DotaDatabase(const std::string& filename = "dota_save.db");
    ~DotaDatabase();

    bool open();
    void close();
    bool initTables();

    bool saveMatchState(const DotaEngine& engine);
    bool loadMatchState(DotaEngine& engine);
};

#endif // DOTA_DATABASE_H
