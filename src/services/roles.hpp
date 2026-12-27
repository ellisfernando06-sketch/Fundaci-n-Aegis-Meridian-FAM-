#pragma once

#include <dpp/dpp.h>
#include <string>
#include <vector>
#include "../data/organigrama.hpp"

namespace Roles {
    inline void aplicar_cuarentena(dpp::cluster& bot, dpp::snowflake guild_id, dpp::snowflake user_id) {
        bot.roles_get(guild_id, [guild_id, user_id, &bot](const dpp::confirmation_callback_t& cb) {
            if (cb.is_error()) return;

            auto roles = std::get<dpp::role_map>(cb.value);
            dpp::snowflake cuarentena_id = 0;

            for (const auto& [id, role] : roles) {
                if (role.name == "Cuarentena" || role.name == "cuarentena") {
                    cuarentena_id = id;
                    break;
                }
            }

            if (cuarentena_id != 0) {
                bot.guild_member_add_role(guild_id, user_id, cuarentena_id);
            }
        });
    }

    inline void sincronizar_colores(dpp::cluster& bot, dpp::snowflake guild_id) {
        std::cout << "[ROLES] Sincronización de colores solicitada" << std::endl;
    }
}
