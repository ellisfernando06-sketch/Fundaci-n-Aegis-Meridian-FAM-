#pragma once

#include <string>
#include <sqlite3.h>
#include <iostream>

class Database {
public:
    Database(const std::string& path);
    ~Database();

    bool init();
    bool execute(const std::string& sql);

private:
    sqlite3* db = nullptr;
    std::string path;
};
