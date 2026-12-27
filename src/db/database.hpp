#pragma once

#include <sqlite3.h>

#include <functional>
#include <string>
#include <vector>

class Database {
public:
    using Parameters = std::vector<std::string>;
    using RowCallback = std::function<void(sqlite3_stmt*)>;

    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool init();

    // SQL sin datos variables. Para valores externos, usar la sobrecarga
    // parametrizada para evitar inyección SQL.
    bool execute(const std::string& sql);
    bool execute(const std::string& sql, const Parameters& parameters);

    // Ejecuta una consulta y entrega cada fila al callback mientras la
    // sentencia permanece válida. Los índices de columna empiezan en cero.
    bool query(
        const std::string& sql,
        const Parameters& parameters,
        const RowCallback& callback
    );

    bool beginTransaction();
    bool commit();
    bool rollback();

    long long lastInsertId() const;
    int changes() const;
    bool isOpen() const noexcept;

private:
    sqlite3* db = nullptr;
    std::string path;

    bool prepareAndBind(
        const std::string& sql,
        const Parameters& parameters,
        sqlite3_stmt** statement
    );
    bool columnExists(const std::string& table, const std::string& column);
    bool addColumnIfMissing(
        const std::string& table,
        const std::string& column,
        const std::string& definition
    );
    void logError(const std::string& operation) const;
};
