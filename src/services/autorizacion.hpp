#pragma once

#include <dpp/dpp.h>

#include <algorithm>
#include <cctype>
#include <functional>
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

/* Vincula automáticamente roles que coincidan exactamente con claves
 * o nombres oficiales. No modifica ni elimina roles del servidor. */
inline void sincronizarMapaRoles(
    dpp::cluster& bot,
    dpp::snowflake guildId,
    Database& db,
    std::function<void()> alTerminar = {}
) {
    bot.roles_get(guildId, [&db, alTerminar](const dpp::confirmation_callback_t& callback) {
        if (callback.is_error()) {
            std::cerr << "[AUTH] No se pudieron leer los roles del servidor."
                      << std::endl;
            return;
        }

        const auto roles = std::get<dpp::role_map>(callback.value);
        int vinculados = 0;

        for (const auto& [roleId, role] : roles) {
            if (role.is_managed()) continue;
            const std::string id = std::to_string(roleId);

            for (const auto& cargo : Organigrama::cargos) {
                if (coincide(role.name, cargo.key) || coincide(role.name, cargo.nombre)) {
                    if (db.execute(
                        "INSERT INTO roles_map(role_key, discord_role_id) VALUES(?, ?) "
                        "ON CONFLICT(role_key) DO UPDATE SET "
                        "discord_role_id = excluded.discord_role_id, "
                        "updated_at = CURRENT_TIMESTAMP",
                        {cargo.key, id}
                    )) ++vinculados;
                }
            }

            for (const auto& llave : Organigrama::llaves) {
                if (coincide(role.name, llave.key) || coincide(role.name, llave.nombre)) {
                    if (db.execute(
                        "INSERT INTO roles_map(role_key, discord_role_id) VALUES(?, ?) "
                        "ON CONFLICT(role_key) DO UPDATE SET "
                        "discord_role_id = excluded.discord_role_id, "
                        "updated_at = CURRENT_TIMESTAMP",
                        {llave.key, id}
                    )) ++vinculados;
                }
            }
        }

        std::cout << "[AUTH] Roles institucionales vinculados: "
                  << vinculados << std::endl;

        if (alTerminar) alTerminar();
    });
}

inline bool miembroTieneLlave(
    const dpp::guild_member& miembro,
    Database& db,
    const Organigrama::LlaveAcceso& llave
) {
    for (const auto& roleId : miembro.get_roles()) {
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

    // Todo comando no público y no asignado a una llave se deniega.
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

/* Oculta el comando a @everyone y lo habilita para los roles vinculados.
 * Discord permite hasta 10 excepciones por comando. */
inline void configurarPermisosDiscord(
    dpp::cluster& bot,
    dpp::snowflake guildId,
    dpp::slashcommand comando,
    Database& db
) {
    comando.disable_default_permissions();
    comando.add_permission(dpp::command_permission(guildId, dpp::cpt_role, false));

    std::vector<dpp::snowflake> agregados;

    for (const auto& llave : Organigrama::llaves) {
        if (!Organigrama::llave_autoriza_comando(llave.key, comando.name)) continue;

        std::vector<std::string> keys = llave.cargos;
        keys.push_back(llave.key);

        for (const auto& key : keys) {
            if (agregados.size() >= 9) break;

            const bool ok = db.query(
                "SELECT discord_role_id FROM roles_map WHERE role_key = ?",
                {key},
                [&](sqlite3_stmt* row) {
                    const auto* raw = reinterpret_cast<const char*>(
                        sqlite3_column_text(row, 0)
                    );
                    if (!raw) return;

                    try {
                        const dpp::snowflake roleId = std::stoull(raw);
                        if (std::find(agregados.begin(), agregados.end(), roleId)
                            == agregados.end()) {
                            agregados.push_back(roleId);
                            comando.add_permission(
                                dpp::command_permission(roleId, dpp::cpt_role, true)
                            );
                        }
                    } catch (...) {
                        std::cerr << "[AUTH] ID de rol no válido en roles_map."
                                  << std::endl;
                    }
                }
            );

            if (!ok) {
                std::cerr << "[AUTH] Error consultando roles para /"
                          << comando.name << std::endl;
                return;
            }
        }
    }

    bot.guild_command_edit_permissions(
        comando,
        guildId,
        [nombre = comando.name, cantidad = agregados.size()]
        (const dpp::confirmation_callback_t& callback) {
            if (callback.is_error()) {
                std::cerr << "[AUTH] No se pudieron actualizar permisos de /"
                          << nombre << std::endl;
                return;
            }
            std::cout << "[AUTH] Visibilidad de /" << nombre
                      << " configurada. Roles autorizados: "
                      << cantidad << std::endl;
        }
    );
}

} // namespace Autorizacion
