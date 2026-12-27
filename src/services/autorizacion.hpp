#pragma once

#include <dpp/dpp.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#include "../data/organigrama.hpp"
#include "../db/database.hpp"

namespace Autorizacion {

inline std::string normalizar(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    value.erase(std::remove_if(value.begin(), value.end(),
        [](unsigned char c) { return !std::isalnum(c); }), value.end());
    return value;
}

inline bool coincide(const std::string& a, const std::string& b) {
    return !a.empty() && normalizar(a) == normalizar(b);
}

/* Vincula automáticamente los roles de Discord que coincidan exactamente
 * con las claves o nombres oficiales del catálogo institucional. */
inline void sincronizarMapaRoles(
    dpp::cluster& bot,
    dpp::snowflake guildId,
    Database& db
) {
    bot.roles_get(guildId, [&db](const dpp::confirmation_callback_t& callback) {
        if (callback.is_error()) {
            std::cerr << "[AUTH] No se pudieron leer los roles del servidor."
                      << std::endl;
            return;
        }

        const auto roles = std::get<dpp::role_map>(callback.value);
        int vinculados = 0;

        for (const auto& [roleId, role] : roles) {
            if (role.managed) continue;
            const std::string id = std::to_string(roleId);

            for (const auto& cargo : Organigrama::cargos) {
                if (coincide(role.name, cargo.key) ||
                    coincide(role.name, cargo.nombre)) {
                    if (db.execute(
                        "INSERT INTO roles_map(role_key, discord_role_id) VALUES(?, ?) "
                        "ON CONFLICT(role_key) DO UPDATE SET "
                        "discord_role_id = excluded.discord_role_id, "
                        "updated_at = CURRENT_TIMESTAMP",
                        {cargo.key, id}
                    )) {
                        ++vinculados;
                    }
                }
            }

            for (const auto& llave : Organigrama::llaves) {
                if (coincide(role.name, llave.key) ||
                    coincide(role.name, llave.nombre)) {
                    if (db.execute(
                        "INSERT INTO roles_map(role_key, discord_role_id) VALUES(?, ?) "
                        "ON CONFLICT(role_key) DO UPDATE SET "
                        "discord_role_id = excluded.discord_role_id, "
                        "updated_at = CURRENT_TIMESTAMP",
                        {llave.key, id}
                    )) {
                        ++vinculados;
                    }
                }
            }
        }

        std::cout << "[AUTH] Roles institucionales vinculados: "
                  << vinculados << std::endl;
    });
}

inline bool miembroTieneLlave(
    const dpp::guild_member& miembro,
    Database& db,
    const Organigrama::LlaveAcceso& llave
) {
    for (const auto& roleId : miembro.roles) {
        const std::string discordRoleId = std::to_string(roleId);
        bool autorizado = false;

        const bool consultado = db.query(
            "SELECT role_key FROM roles_map WHERE discord_role_id = ?",
            {discordRoleId},
            [&](sqlite3_stmt* row) {
                const auto* raw = reinterpret_cast<const char*>(
                    sqlite3_column_text(row, 0)
                );
                if (!raw) return;

                const std::string roleKey(raw);
                if (roleKey == llave.key ||
                    std::find(llave.cargos.begin(), llave.cargos.end(), roleKey)
                        != llave.cargos.end()) {
                    autorizado = true;
                }
            }
        );

        if (!consultado) return false;
        if (autorizado) return true;
    }

    return false;
}

inline bool verificar(
    const dpp::slashcommand_t& event,
    Database& db,
    const std::string& comando,
    std::string* llaveConcedida = nullptr
) {
    if (Organigrama::comando_publico(comando)) return true;
    if (!event.command.guild_id) return false;

    for (const auto& llave : Organigrama::llaves) {
        if (!Organigrama::llave_autoriza_comando(llave.key, comando)) continue;

        if (miembroTieneLlave(event.command.member, db, llave)) {
            if (llaveConcedida) *llaveConcedida = llave.nombre;
            return true;
        }
    }

    // Denegar por defecto si no existe una llave que autorice el comando.
    return false;
}

inline void registrarDenegacion(
    Database& db,
    const std::string& usuarioId,
    const std::string& comando
) {
    db.execute(
        "INSERT INTO audit_logs(actor_id, action, details) VALUES(?, ?, ?)",
        {usuarioId, "ACCESO.DENEGADO", "Comando: /" + comando}
    );
}

/* Los comandos privados se ocultan a @everyone y se habilitan solo
 * para los roles institucionales vinculados en roles_map. Discord admite
 * hasta 10 excepciones por comando; se reserva una para @everyone. */
inline void configurarPermisosDiscord(
    dpp::cluster& bot,
    dpp::snowflake guildId,
    dpp::slashcommand comando,
    Database& db
) {
    std::vector<dpp::command_permission> permisos;
    permisos.emplace_back(guildId, dpp::cpt_role, false);

    for (const auto& llave : Organigrama::llaves) {
        if (!Organigrama::llave_autoriza_comando(llave.key, comando.name)) continue;

        std::vector<std::string> keys = llave.cargos;
        keys.push_back(llave.key);

        for (const auto& key : keys) {
            bool agregado = false;
            const bool ok = db.query(
                "SELECT discord_role_id FROM roles_map WHERE role_key = ?",
                {key},
                [&](sqlite3_stmt* row) {
                    const auto* raw = reinterpret_cast<const char*>(
                        sqlite3_column_text(row, 0)
                    );
                    if (!raw || permisos.size() >= 10) return;

                    const dpp::snowflake id = std::stoull(raw);
                    const auto existente = std::find_if(
                        permisos.begin(), permisos.end(),
                        [id](const dpp::command_permission& p) { return p.id == id; }
                    );
                    if (existente == permisos.end()) {
                        permisos.emplace_back(id, dpp::cpt_role, true);
                    }
                    agregado = true;
                }
            );
            if (!ok) {
                std::cerr << "[AUTH] No se pudo consultar el mapa de roles."
                          << std::endl;
                return;
            }
            (void)agregado;
        }
    }

    comando.permissions = permisos;
    bot.guild_command_edit_permissions(
        comando,
        guildId,
        [nombre = comando.name](const dpp::confirmation_callback_t& callback) {
            if (callback.is_error()) {
                std::cerr << "[AUTH] No se pudieron actualizar permisos de /"
                          << nombre << std::endl;
                return;
            }
            std::cout << "[AUTH] Visibilidad restringida configurada para /"
                      << nombre << std::endl;
        }
    );
}

} // namespace Autorizacion
