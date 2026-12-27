#pragma once

#include <dpp/dpp.h>
#include <string>
#include <vector>
#include "../utils/ui.hpp"
#include "../db/database.hpp"

namespace Condecoraciones {
    inline void mostrar_formulario_crear(const dpp::slashcommand_t& event) {
        dpp::interaction_modal_response modal("condecoracion_crear_modal", "Crear condecoración");

        modal.add_component(
            dpp::component()
                .set_label("Nombre de la condecoración")
                .set_id("nombre")
                .set_type(dpp::cot_text)
                .set_min_length(3)
                .set_max_length(80)
                .set_required(true)
                .set_placeholder("Ej: Medalla al Valor")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Descripción")
                .set_id("descripcion")
                .set_type(dpp::cot_text)
                .set_text_style(dpp::text_paragraph)
                .set_min_length(5)
                .set_max_length(500)
                .set_required(true)
                .set_placeholder("Motivo o descripción de la condecoración")
        );

        event.dialog(modal);
    }

    inline void procesar_crear(const dpp::form_submit_t& event, Database& db) {
        std::string nombre = std::get<std::string>(event.components[0].components[0].value);
        std::string descripcion = std::get<std::string>(event.components[1].components[0].value);

        std::string sql = "INSERT OR IGNORE INTO condecoraciones (nombre, descripcion) VALUES ('" + nombre + "', '" + descripcion + "');";
        bool ok = db.execute(sql);

        if (ok) {
            dpp::embed embed = UI::embed_exito("Condecoración creada", "La condecoración ha sido registrada.");
            embed.add_field("Nombre", nombre, true);
            embed.add_field("Descripción", descripcion, false);
            event.reply(dpp::message(event.command.channel_id, embed));
        } else {
            event.reply(UI::embed_error("Error", "No se pudo crear la condecoración."));
        }
    }
}
