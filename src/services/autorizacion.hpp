#pragma once

#include <dpp/dpp.h>

#include <algorithm>
#include <string>
#include <vector>

#include "../data/organigrama.hpp"
#include "../db/database.hpp"

namespace Autorizacion {

/*
 * La relación cargo/llave -> rol de Discord se guarda en roles_map.
 * El usuario obtiene acceso únicamente si uno de los IDs de sus roles
 * corresponde a una llave que autoriza el comando solicitado.
 */

inline bool miembroTieneLlave(
    const dpp::guild_member& miembro,
    Database& db,
    const Organigrama::LlaveAcceso& llave
) {
    bool autorizado = false;

    for (const auto& roleId : miembro.roles) {
        const std::string discordRoleId = std::to_string(roleId);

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

        if (!consultado) {
            return false;
        }
        if (autorizado) {
            return true;
        }
    }

    return false;
}

inline bool verificar(
    const dpp::slashcommand_t& event,
    Database& db,
    const std::string& comando,
    std::string* llaveConcedida = nullptr
) {
    if (Organigrama::comando_publico(comando)) {
        return true;
    }

    if (!event.command.guild_id) {
        return false;
    }

    for (const auto& llave : Organigrama::llaves) {
        if (!Organigrama::llave_autoriza_comando(llave.key, comando)) {
            continue;
        }

        if (miembroTieneLlave(event.command.member, db, llave)) {
            if (llaveConcedida) {
                *llaveConcedida = llave.nombre;
            }
            return true;
        }
    }

    // Un comando no incluido en el catálogo se deniega por defecto.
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

} // namespace Autorizacion
