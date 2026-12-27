#pragma once

#include <dpp/dpp.h>
#include <string>
#include <vector>

namespace Canales {
    struct CanalConfig {
        std::string nombre;
        std::string categoria;
        std::string topic;
    };

    inline const std::vector<CanalConfig> canales_base = {
        {"bienvenida", "Información", "Canal de bienvenida"},
        {"reglas", "Información", "Reglas de la Fundación"},
        {"anuncios", "Información", "Anuncios oficiales"},
        {"general", "General", "Chat general"},
        {"tickets", "Soporte", "Categoría de tickets"}
    };

    inline void crear_canales_base(dpp::cluster& bot, dpp::snowflake guild_id) {
        for (const auto& cfg : canales_base) {
            dpp::channel canal;
            canal.name = cfg.nombre;
            canal.guild_id = guild_id;
            canal.topic = cfg.topic;
            canal.type = dpp::channel_type::CHANNEL_TEXT;

            bot.channel_create(canal);
        }
    }
}
