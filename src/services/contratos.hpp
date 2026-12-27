#pragma once

#include <dpp/dpp.h>
#include <string>
#include "../utils/ui.hpp"

namespace Contratos {
    inline void mostrar_formulario_contrato(const dpp::slashcommand_t& event) {
        dpp::interaction_modal_response modal("contrato_modal", "Nuevo Contrato");

        modal.add_component(
            dpp::component()
                .set_label("Nombre completo")
                .set_id("nombre")
                .set_type(dpp::cot_text)
                .set_min_length(3)
                .set_max_length(100)
                .set_required(true)
                .set_placeholder("Nombre y apellidos")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Departamento o área")
                .set_id("departamento")
                .set_type(dpp::cot_text)
                .set_min_length(2)
                .set_max_length(60)
                .set_required(true)
                .set_placeholder("Ej: Investigación, Seguridad, Logística")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Motivo del contrato")
                .set_id("motivo")
                .set_type(dpp::cot_text)
                .set_text_style(dpp::text_paragraph)
                .set_min_length(20)
                .set_max_length(1000)
                .set_required(true)
                .set_placeholder("Describe con claridad el propósito y alcance del contrato...")
        );

        event.dialog(modal);
    }

    inline void procesar_contrato(const dpp::form_submit_t& event) {
        std::string nombre = std::get<std::string>(event.components[0].components[0].value);
        std::string departamento = std::get<std::string>(event.components[1].components[0].value);
        std::string motivo = std::get<std::string>(event.components[2].components[0].value);

        std::string descripcion =
            "Contrato de confidencialidad y servicio registrado.\n\n"
            "Queda pendiente de revisión por el personal autorizado.";

        dpp::embed embed = UI::crear_embed_base("Contrato registrado", descripcion);
        embed.set_color(UI::COLOR_CUSTODES);
        embed.add_field("Solicitante", nombre, true);
        embed.add_field("Departamento", departamento, true);
        embed.add_field("Estado", "Pendiente de revisión", true);
        embed.add_field("Motivo", motivo, false);
        embed.set_thumbnail(event.command.usr.get_avatar_url());

        event.reply(dpp::message(event.command.channel_id, embed));
    }
}
