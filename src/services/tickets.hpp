#pragma once

#include <dpp/dpp.h>
#include <string>
#include "../utils/ui.hpp"
#include "../db/database.hpp"

namespace Tickets {
    inline void crear_ticket(dpp::cluster& bot, Database& db, const dpp::slashcommand_t& event) {
        dpp::snowflake user_id = event.command.usr.id;
        dpp::snowflake guild_id = event.command.guild_id;
        std::string username = event.command.usr.username;

        dpp::channel canal;
        canal.name = "ticket-" + username;
        canal.set_type(dpp::CHANNEL_TEXT);
        canal.guild_id = guild_id;
        canal.topic = "Ticket de soporte · " + username;

        bot.channel_create(canal, [&bot, user_id, username, &event](const dpp::confirmation_callback_t& cb) {
            if (cb.is_error()) {
                event.reply(UI::embed_error("Error al crear ticket", "No se pudo crear el canal.\nIntenta de nuevo más tarde."));
                return;
            }

            auto canal_creado = std::get<dpp::channel>(cb.value);

            uint64_t permisos = dpp::p_view_channel |
                                dpp::p_send_messages |
                                dpp::p_read_message_history |
                                dpp::p_attach_files;

            bot.channel_edit_permissions(
                canal_creado.id,
                user_id,
                permisos,
                0,
                true
            );

            // Embed principal del ticket
            std::string descripcion =
                "Gracias por contactar con la Fundación Aegis-Meridian.\n\n"
                "Un miembro del personal atenderá tu solicitud lo antes posible.\n"
                "Por favor, describe tu caso con claridad.";

            dpp::embed embed = UI::crear_embed_base("Ticket abierto", descripcion);
            embed.add_field("Usuario", "<@" + std::to_string(user_id) + ">", true);
            embed.add_field("Estado", "Abierto", true);
            embed.add_field("ID", std::to_string(canal_creado.id), false);
            embed.set_thumbnail(event.command.usr.get_avatar_url());

            dpp::message msg(canal_creado.id, embed);
            msg.add_component(
                dpp::component()
                    .add_component(dpp::component()
                        .set_label("Cerrar ticket")
                        .set_type(dpp::cot_button)
                        .set_style(dpp::cos_danger)
                        .set_emoji("🔒")
                        .set_id("cerrar_ticket_" + std::to_string(canal_creado.id)))
            );

            bot.message_create(msg);

            // Respuesta al usuario
            dpp::embed reply_embed = UI::embed_exito(
                "Ticket creado",
                "Tu ticket ha sido abierto correctamente."
            );
            reply_embed.add_field("Canal", "<#" + std::to_string(canal_creado.id) + ">", false);

            event.reply(dpp::message(event.command.channel_id, reply_embed).set_flags(dpp::m_ephemeral));
        });
    }
}
