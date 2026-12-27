#include "database.hpp"

Database::Database(const std::string& path) : path(path) {}

Database::~Database() {
    if (db) {
        sqlite3_close(db);
    }
}

bool Database::init() {
    int rc = sqlite3_open(path.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] No se pudo abrir la base de datos: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }

    const char* schema = R"(
        CREATE TABLE IF NOT EXISTS perfiles (
            user_id TEXT PRIMARY KEY,
            nombre TEXT,
            alias TEXT,
            edad TEXT,
            fecha_nacimiento TEXT,
            genero TEXT,
            nacionalidad TEXT,
            discord_user TEXT,
            roblox_user TEXT,
            expediente TEXT,
            rango TEXT,
            cargo TEXT,
            departamento TEXT,
            sede TEXT,
            nivel_autorizacion INTEGER DEFAULT 0,
            superior TEXT,
            estado TEXT DEFAULT 'Activo',
            fecha_ingreso TEXT,
            historia TEXT,
            habilidades TEXT,
            equipo TEXT,
            contacto_emergencia TEXT,
            creado_en TEXT
        );

        CREATE TABLE IF NOT EXISTS condecoraciones (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            nombre TEXT UNIQUE,
            descripcion TEXT,
            creado_en TEXT
        );

        CREATE TABLE IF NOT EXISTS perfil_condecoraciones (
            user_id TEXT,
            condecoracion_id INTEGER,
            fecha TEXT,
            motivo TEXT,
            otorgada_por TEXT,
            PRIMARY KEY (user_id, condecoracion_id)
        );

        CREATE TABLE IF NOT EXISTS tickets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id TEXT,
            canal_id TEXT,
            estado TEXT DEFAULT 'abierto',
            creado_en TEXT
        );
    )";

    return execute(schema);
}

bool Database::execute(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error SQL: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}
