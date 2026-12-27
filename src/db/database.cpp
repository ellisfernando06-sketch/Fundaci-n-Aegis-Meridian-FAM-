#include "database.hpp"

#include <iostream>
#include <utility>

Database::Database(const std::string& databasePath)
    : path(databasePath) {}

Database::~Database() {
    if (db) {
        sqlite3_close_v2(db);
        db = nullptr;
    }
}

void Database::logError(const std::string& operation) const {
    std::cerr << "[DB] " << operation << ": "
              << (db ? sqlite3_errmsg(db) : "base de datos no abierta")
              << std::endl;
}

bool Database::isOpen() const noexcept {
    return db != nullptr;
}

bool Database::prepareAndBind(
    const std::string& sql,
    const Parameters& parameters,
    sqlite3_stmt** statement
) {
    if (!db || !statement) {
        logError("No se pudo preparar la consulta");
        return false;
    }

    *statement = nullptr;
    const int prepareResult = sqlite3_prepare_v2(
        db, sql.c_str(), static_cast<int>(sql.size()), statement, nullptr
    );

    if (prepareResult != SQLITE_OK) {
        logError("Error al preparar SQL");
        return false;
    }

    const int expected = sqlite3_bind_parameter_count(*statement);
    if (expected != static_cast<int>(parameters.size())) {
        std::cerr << "[DB] Cantidad de parámetros incorrecta. Esperados: "
                  << expected << ", recibidos: " << parameters.size()
                  << std::endl;
        sqlite3_finalize(*statement);
        *statement = nullptr;
        return false;
    }

    for (int i = 0; i < expected; ++i) {
        const auto& value = parameters[static_cast<std::size_t>(i)];
        const int bindResult = sqlite3_bind_text(
            *statement,
            i + 1,
            value.c_str(),
            static_cast<int>(value.size()),
            SQLITE_TRANSIENT
        );

        if (bindResult != SQLITE_OK) {
            logError("Error al enlazar parámetros");
            sqlite3_finalize(*statement);
            *statement = nullptr;
            return false;
        }
    }

    return true;
}

bool Database::execute(const std::string& sql) {
    if (!db) {
        logError("No se puede ejecutar SQL");
        return false;
    }

    char* errorMessage = nullptr;
    const int result = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errorMessage);

    if (result != SQLITE_OK) {
        std::cerr << "[DB] Error SQL: "
                  << (errorMessage ? errorMessage : sqlite3_errmsg(db))
                  << std::endl;
        sqlite3_free(errorMessage);
        return false;
    }

    return true;
}

bool Database::execute(const std::string& sql, const Parameters& parameters) {
    sqlite3_stmt* statement = nullptr;
    if (!prepareAndBind(sql, parameters, &statement)) {
        return false;
    }

    const int result = sqlite3_step(statement);
    const bool success = result == SQLITE_DONE;
    if (!success) {
        logError("Error al ejecutar sentencia parametrizada");
    }

    sqlite3_finalize(statement);
    return success;
}

bool Database::query(
    const std::string& sql,
    const Parameters& parameters,
    const RowCallback& callback
) {
    sqlite3_stmt* statement = nullptr;
    if (!prepareAndBind(sql, parameters, &statement)) {
        return false;
    }

    int result = SQLITE_ROW;
    while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
        if (callback) {
            callback(statement);
        }
    }

    const bool success = result == SQLITE_DONE;
    if (!success) {
        logError("Error al consultar registros");
    }

    sqlite3_finalize(statement);
    return success;
}

bool Database::beginTransaction() {
    return execute("BEGIN IMMEDIATE TRANSACTION;");
}

bool Database::commit() {
    return execute("COMMIT;");
}

bool Database::rollback() {
    return execute("ROLLBACK;");
}

long long Database::lastInsertId() const {
    return db ? sqlite3_last_insert_rowid(db) : 0;
}

int Database::changes() const {
    return db ? sqlite3_changes(db) : 0;
}

bool Database::columnExists(
    const std::string& table,
    const std::string& column
) {
    // table procede exclusivamente de constantes internas de migración.
    bool found = false;
    const std::string sql = "PRAGMA table_info(" + table + ");";

    if (!query(sql, {}, [&](sqlite3_stmt* row) {
        const auto* name = reinterpret_cast<const char*>(
            sqlite3_column_text(row, 1)
        );
        if (name && column == name) {
            found = true;
        }
    })) {
        return false;
    }

    return found;
}

bool Database::addColumnIfMissing(
    const std::string& table,
    const std::string& column,
    const std::string& definition
) {
    if (columnExists(table, column)) {
        return true;
    }

    return execute(
        "ALTER TABLE " + table + " ADD COLUMN " + column + " " + definition + ";"
    );
}

bool Database::init() {
    const int openResult = sqlite3_open_v2(
        path.c_str(),
        &db,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr
    );

    if (openResult != SQLITE_OK) {
        logError("No se pudo abrir la base de datos");
        if (db) {
            sqlite3_close_v2(db);
            db = nullptr;
        }
        return false;
    }

    sqlite3_busy_timeout(db, 5000);

    if (!execute("PRAGMA foreign_keys = ON;") ||
        !execute("PRAGMA journal_mode = WAL;") ||
        !execute("PRAGMA synchronous = NORMAL;")) {
        return false;
    }

    if (!beginTransaction()) {
        return false;
    }

    const char* schema = R"SQL(
        CREATE TABLE IF NOT EXISTS perfiles (
            user_id TEXT PRIMARY KEY,
            nombre TEXT,
            roblox_id TEXT,
            verificado INTEGER NOT NULL DEFAULT 0,
            creado_en TEXT
        );

        CREATE TABLE IF NOT EXISTS tickets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT,
            canal_id TEXT,
            estado TEXT NOT NULL DEFAULT 'abierto',
            creado_en TEXT
        );

        CREATE TABLE IF NOT EXISTS schema_migrations (
            version INTEGER PRIMARY KEY,
            description TEXT NOT NULL,
            applied_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS audit_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            actor_id TEXT,
            target_id TEXT,
            action TEXT NOT NULL,
            details TEXT,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS system_config (
            config_key TEXT PRIMARY KEY,
            config_value TEXT NOT NULL,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS roles_map (
            role_key TEXT PRIMARY KEY,
            discord_role_id TEXT NOT NULL,
            updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS historial_personal (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            actor_id TEXT,
            action TEXT NOT NULL,
            details TEXT,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS llaves_titulares (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            key_code TEXT NOT NULL,
            granted_by TEXT,
            granted_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            expires_at TEXT,
            active INTEGER NOT NULL DEFAULT 1
        );

        CREATE TABLE IF NOT EXISTS solicitudes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            codigo TEXT UNIQUE,
            user_id TEXT NOT NULL,
            area_key TEXT,
            estado TEXT NOT NULL DEFAULT 'pendiente',
            reviewer_id TEXT,
            motivo TEXT,
            message_id TEXT,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            reviewed_at TEXT
        );

        CREATE TABLE IF NOT EXISTS turnos (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            codigo TEXT UNIQUE,
            user_id TEXT NOT NULL,
            estado TEXT NOT NULL DEFAULT 'activo',
            opened_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            closed_at TEXT
        );

        CREATE TABLE IF NOT EXISTS radio_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            frecuencia TEXT NOT NULL,
            mensaje TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS zonas_acceso (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            zona TEXT NOT NULL,
            nivel INTEGER NOT NULL DEFAULT 0,
            motivo TEXT,
            granted_by TEXT,
            granted_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            expires_at TEXT,
            active INTEGER NOT NULL DEFAULT 1
        );

        CREATE TABLE IF NOT EXISTS registros_sitio (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            sitio TEXT NOT NULL,
            descripcion TEXT,
            actor_id TEXT,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS briefings (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            titulo TEXT NOT NULL,
            contenido TEXT NOT NULL,
            creador_id TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS contratos (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT NOT NULL,
            contenido TEXT,
            estado TEXT NOT NULL DEFAULT 'pendiente',
            reviewer_id TEXT,
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            reviewed_at TEXT
        );

        CREATE INDEX IF NOT EXISTS idx_audit_logs_created_at
            ON audit_logs(created_at);
        CREATE INDEX IF NOT EXISTS idx_historial_personal_user
            ON historial_personal(user_id, created_at);
        CREATE INDEX IF NOT EXISTS idx_llaves_titulares_user_active
            ON llaves_titulares(user_id, active);
        CREATE INDEX IF NOT EXISTS idx_solicitudes_user_estado
            ON solicitudes(user_id, estado);
        CREATE INDEX IF NOT EXISTS idx_turnos_user_estado
            ON turnos(user_id, estado);
        CREATE INDEX IF NOT EXISTS idx_zonas_user_active
            ON zonas_acceso(user_id, active);
    )SQL";

    if (!execute(schema)) {
        rollback();
        return false;
    }

    // Migraciones aditivas: conservan las tablas y los registros existentes.
    const bool migrated =
        addColumnIfMissing("perfiles", "estado", "TEXT NOT NULL DEFAULT 'Visitante'") &&
        addColumnIfMissing("perfiles", "discord_id", "TEXT") &&
        addColumnIfMissing("perfiles", "nivel_auth", "INTEGER NOT NULL DEFAULT 0") &&
        addColumnIfMissing("perfiles", "area_key", "TEXT") &&
        addColumnIfMissing("perfiles", "cargo_key", "TEXT") &&
        addColumnIfMissing("perfiles", "verificado_en", "TEXT") &&
        addColumnIfMissing("perfiles", "actualizado_en", "TEXT") &&
        addColumnIfMissing("tickets", "asunto", "TEXT") &&
        addColumnIfMissing("tickets", "cerrado_por", "TEXT") &&
        addColumnIfMissing("tickets", "cerrado_en", "TEXT");

    if (!migrated) {
        rollback();
        return false;
    }

    if (!execute(
        "INSERT OR IGNORE INTO schema_migrations(version, description) "
        "VALUES(1, 'Esquema base FAM y migraciones aditivas');"
    )) {
        rollback();
        return false;
    }

    if (!commit()) {
        rollback();
        return false;
    }

    std::cout << "[DB] Base de datos inicializada y migraciones verificadas."
              << std::endl;
    return true;
}
