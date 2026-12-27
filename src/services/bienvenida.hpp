#pragma once

#include <dpp/dpp.h>
#include <string>

namespace Bienvenida {
    inline void enviar_bienvenida(dpp::cluster& bot, dpp::snowflake guild_id, dpp::snowflake canal_bienvenida, const dpp::user& usuario) {
        dpp::embed embed;
        embed.set_title("Bienvenido a la Fundación Aegis-Meridian")
             .set_description("Has ingresado a la Fundación. Por favor, completa tu verificación.")
             .set_color(0x1A1A2E)
             .add_field("Usuario", usuario.username)
             .set_footer(dpp::embed_footer().set_text("Custodes Veritatis"));

        dpp::message msg(canal_bienvenida, embed);
        msg.content = "<@" + std::to_string(usuario.id) + ">";

        bot.message_create(msg);
    }
}
