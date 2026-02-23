#include "pch.h"
#include "DatabaseManager.h"
#include <iostream>



DatabaseManager::DatabaseManager()
    : m_db(nullptr)
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const std::string& dbPath)
{
    if (sqlite3_open(dbPath.c_str(), &m_db) != SQLITE_OK)
    {
        std::cerr << "Database open failed: "
            << sqlite3_errmsg(m_db) << "\n";
        return false;
    }

    // Enable foreign keys (good habit)
    sqlite3_exec(m_db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);

    return true;
}

void DatabaseManager::close()
{
    if (m_db)
    {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

bool DatabaseManager::createTables()
{
    if (!m_db)
        return false;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS Media ("
        "Id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "FileName TEXT NOT NULL UNIQUE,"
        "Category TEXT,"
        "Duration INTEGER NOT NULL,"
        "TimeLastPlayed TEXT,"
        "IsCopyrighted INTEGER NOT NULL DEFAULT 0"
        ");";

    char* errMsg = nullptr;

    if (sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK)
    {
        std::cerr << "Create table failed: "
            << (errMsg ? errMsg : "") << "\n";

        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

//
bool DatabaseManager::insertMedia(
    const std::string& fileName,
    const std::string& category,
    int durationMs,
    bool isCopyrighted)
{
    if (!m_db)
        return false;

    const char* sql =
        "INSERT INTO Media "
        "(FileName, Category, Duration, TimeLastPlayed, IsCopyrighted) "
        "VALUES (?, ?, ?, NULL, ?);";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        std::cerr << "Prepare failed: "
            << sqlite3_errmsg(m_db) << "\n";
        return false;
    }

    // Bind safely
    sqlite3_bind_text(stmt, 1, fileName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, durationMs);
    sqlite3_bind_int(stmt, 4, isCopyrighted ? 1 : 0);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    if (!success)
    {
        std::cerr << "Insert failed: "
            << sqlite3_errmsg(m_db) << "\n";
    }

    sqlite3_finalize(stmt);
    return success;
}

//
std::vector<MediaRecord> DatabaseManager::getAllMedia()
{
    std::vector<MediaRecord> result;

    if (!m_db)
        return result;

    const char* sql =
        "SELECT Id, FileName, Category, Duration, "
        "TimeLastPlayed, IsCopyrighted "
        "FROM Media "
        "ORDER BY Id DESC;";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        std::cerr << "Select prepare failed: "
            << sqlite3_errmsg(m_db) << "\n";
        return result;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        MediaRecord record;

        record.id = sqlite3_column_int(stmt, 0);

        const unsigned char* fileName =
            sqlite3_column_text(stmt, 1);

        const unsigned char* category =
            sqlite3_column_text(stmt, 2);

        record.durationMs =
            sqlite3_column_int(stmt, 3);

        const unsigned char* lastPlayed =
            sqlite3_column_text(stmt, 4);

        int copyright =
            sqlite3_column_int(stmt, 5);

        record.fileName =
            fileName ? reinterpret_cast<const char*>(fileName) : "";

        record.category =
            category ? reinterpret_cast<const char*>(category) : "";

        record.lastPlayed =
            lastPlayed ? reinterpret_cast<const char*>(lastPlayed) : "";

        record.isCopyrighted =
            (copyright != 0);

        result.push_back(record);
    }

    sqlite3_finalize(stmt);
    return result;
}

bool DatabaseManager::toggleCopyright(int id)
{
    if (!m_db)
        return false;

    const char* sql =
        "UPDATE Media "
        "SET IsCopyrighted = "
        "CASE IsCopyrighted WHEN 1 THEN 0 ELSE 1 END "
        "WHERE Id = ?;";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return false;

    sqlite3_bind_int(stmt, 1, id);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    return success;
}