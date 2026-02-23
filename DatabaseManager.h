#pragma once
#include "sqlite3.h"
#include <string>
#include <vector>

struct MediaRecord
{
    int id;
    std::string fileName;
    std::string category;
    int durationMs;
    std::string lastPlayed;
    bool isCopyrighted;
};

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool open(const std::string& dbPath);
    void close();
    bool createTables();

    bool insertMedia(
        const std::string& fileName,
        const std::string& category,
        int durationMs,
        bool isCopyrighted);

    sqlite3* getDB();

    std::vector<MediaRecord> getAllMedia();
    bool toggleCopyright(int id);
    

private:
    sqlite3* m_db;

};