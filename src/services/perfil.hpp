#pragma once

#include <dpp/dpp.h>
#include <string>
#include "../utils/ui.hpp"
#include "../db/database.hpp"

namespace Perfil {
    inline void mostrar_formulario_crear(const dpp::slashcommand_t& event) {
        dpp::interaction_modal_response modal("perfil_crear_modal", "Crear perfil");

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
                .set_label("Alias / Nombre en clave")
                .set_id("alias")
                .set_type(dpp::cot_text)
                .set_min_length(1)
                .set_max_length(50)
                .set_required(false)
                .set_placeholder("Opcional")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Rango")
                .set_id("rango")
                .set_type(dpp::cot_text)
                .set_min_length(2)
                .set_max_length(50)
                .set_required(true)
                .set_placeholder("Ej: Investigador, Recluta")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Departamento / Área")
                .set_id("departamento")
                .set_type(dpp::cot_text)
                .set_min_length(2)
                .set_max_length(60)
                .set_required(true)
                .set_placeholder("Ej: Investigación, Seguridad")
        );

        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Usuario de Roblox")
                .set_id("roblox")
                .set_type(dpp::cot_text)
                .set_min_length(0)
                .set_max_length(20)
                .set_required(false)
                .set_placeholder("Opcional")
        );

        event.dialog(modal);
    }

    inline void procesar_crear(const dpp::form_submit_t& event, Database& db) {
        std::string nombre = std::get<std::string>(event.components[0].components[0].value);
        std::string alias = std::get<std::string>(event.components[1].components[0].value);
        std::string rango = std::get<std::string>(event.components[2].components[0].value);
        std::string departamento = std::get<std::string>(event.components[3].components[0].value);
        std::string roblox = std::get<std::string>(event.components[4].components[0].value);

        std::string sql = "INSERT OR REPLACE INTO perfiles (user_id, nombre, alias, rango, departamento, roblox_user, discord_user) VALUES ('"
                          + std::to_string(event.command.usr.id) + "', '" + nombre + "', '" + alias + "', '" + rango + "', '" + departamento + "', '" + roblox + "', '" + event.command.usr.username + "');";
        db.execute(sql);

        dpp::embed embed = UI::embed_exito("Perfil creado", "La ficha ha sido registrada correctamente.");
        embed.add_field("Nombre", nombre, true);
        embed.add_field("Rango", rango, true);
        embed.add_field("Departamento", departamento, true);
        if (!alias.empty()) embed.add_field("Alias", alias, true);
        if (!roblox.empty()) embed.add_field("Roblox", roblox, true);
        embed.set_thumbnail(event.command.usr.get_avatar_url());

        event.reply(dpp::message(event.command.channel_id, embed).set_flags(dpp::m_ephemeral));
    }
}
