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

inline bool coincideNombreRol(
    const std::string& nombreRol,
    const std::string& clave,
    const std::string& nombre
) {
    const std::string actual = normalizar(nombreRol);
    return (!clave.empty() && actual == normalizar(clave)) ||
           (!nombre.empty() && actual == normalizar(nombre));
}

inline bool rolRepresentaLlave(
    const dpp::role& rol,
    const Organigrama::LlaveAcceso& llave
) {
    if (coincideNombreRol(rol.name, llave.key, llave.nombre)) {
        return true;
    }

    for (const auto& cargoKey : llave.cargos) {
        const auto* cargo = Organigrama::buscar_cargo(cargoKey);
        if (cargo && coincideNombreRol(rol.name, cargo->key, cargo->nombre)) {
            return true;
        }
    }
    return false;
}

inline bool miembroTieneLlave(
    const dpp::guild_member& miembro,
    const Organigrama::LlaveAcceso& llave
) {
    for (const auto& roleId : miembro.get_roles()) {
        const dpp::role* rol = dpp::find_role(roleId);
        if (rol && rolRepresentaLlave(*rol, llave)) {
            return true;
        }
    }
    return false;
}

inline bool verificar(
    const dpp::slashcommand_t& event,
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
        if (miembroTieneLlave(event.command.member, llave)) {
            if (llaveConcedida) {
                *llaveConcedida = llave.nombre;
            }
            return true;
        }
    }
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

inline void configurarPermisosDiscord(
    dpp::cluster& bot,
    dpp::snowflake guildId,
    dpp::slashcommand comando
) {
    bot.roles_get(guildId,
        [&bot, guildId, comando](const dpp::confirmation_callback_t& callback) mutable {
            if (callback.is_error()) {
                std::cerr << "[AUTH] No se pudieron consultar los roles para /"
                          << comando.name << std::endl;
                return;
            }

            const auto roles = std::get<dpp::role_map>(callback.value);
            std::vector<dpp::snowflake> permitidos;

            for (const auto& llave : Organigrama::llaves) {
                if (!Organigrama::llave_autoriza_comando(llave.key, comando.name)) {
                    continue;
                }
                for (const auto& [roleId, rol] : roles) {
                    if (rolRepresentaLlave(rol, llave) &&
                        std::find(permitidos.begin(), permitidos.end(), roleId) == permitidos.end()) {
                        permitidos.push_back(roleId);
                    }
                }
            }

            if (permitidos.empty() || permitidos.size() > 10) {
                std::cerr << "[AUTH] /" << comando.name
                          << " permanece cerrado: roles autorizados encontrados="
                          << permitidos.size() << " (límite de Discord: 10)."
                          << std::endl;
                return;
            }

            for (const auto& roleId : permitidos) {
                comando.add_permission(
                    dpp::command_permission(roleId, dpp::cpt_role, true)
                );
            }

            bot.guild_command_edit_permissions(
                comando,
                guildId,
                [nombre = comando.name](const dpp::confirmation_callback_t& result) {
                    if (result.is_error()) {
                        std::cerr << "[AUTH] Error configurando permisos visibles de /"
                                  << nombre << std::endl;
                        return;
                    }
                    std::cout << "[AUTH] Permisos de Discord sincronizados para /"
                              << nombre << std::endl;
                }
            );
        }
    );
}

} // namespace Autorizacion
