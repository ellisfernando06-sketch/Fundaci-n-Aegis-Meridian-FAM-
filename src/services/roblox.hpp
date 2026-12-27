#pragma once

#include <dpp/dpp.h>
#include <string>
#include "../utils/ui.hpp"
#include "../db/database.hpp"

namespace Roblox {
    inline void mostrar_formulario_verificacion(const dpp::slashcommand_t& event) {
        dpp::interaction_modal_response modal("roblox_modal", "Verificación Roblox");

        modal.add_component(
            dpp::component()
                .set_label("Usuario de Roblox")
                .set_id("usuario_roblox")
                .set_type(dpp::cot_text)
                .set_min_length(3)
                .set_max_length(20)
                .set_required(true)
                .set_placeholder("Nombre de usuario exacto")
        );

        event.dialog(modal);
    }

    inline void procesar_verificacion(const dpp::form_submit_t& event, Database& db) {
        std::string usuario = std::get<std::string>(event.components[0].components[0].value);
        dpp::snowflake user_id = event.command.usr.id;

        std::string sql = "INSERT OR REPLACE INTO perfiles (user_id, roblox_id, verificado) VALUES ('"
                          + std::to_string(user_id) + "', '" + usuario + "', 1);";
        bool ok = db.execute(sql);

        if (ok) {
            std::string descripcion =
                "Tu cuenta de Roblox ha sido vinculada correctamente.\n\n"
                "La verificación queda registrada en el sistema de la Fundación.";

            dpp::embed embed = UI::embed_exito("Verificación completada", descripcion);
            embed.add_field("Usuario Roblox", usuario, true);
            embed.add_field("Estado", "Verificado", true);
            embed.set_thumbnail("https://www.roblox.com/Thumbs/Avatar.ashx?username=" + usuario + "&x=420&y=420");

            event.reply(dpp::message(event.command.channel_id, embed).set_flags(dpp::m_ephemeral));
        } else {
            event.reply(UI::embed_error("Error de verificación", "No se pudo registrar la cuenta.\nIntenta de nuevo."));
        }
    }
}
