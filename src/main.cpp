// ============================================
// Fundación Aegis-Meridian Bot
// Escrito 100% en C++20 (D++ / DPP + SQLite)
// No contiene Java ni JavaScript
// ============================================

#include <dpp/dpp.h>
#include <iostream>
#include <cstdlib>
#include <string>

#include "db/database.hpp"
#include "services/roles.hpp"
#include "services/tickets.hpp"
#include "services/roblox.hpp"
#include "services/contratos.hpp"
#include "services/canales.hpp"
#include "services/bienvenida.hpp"
#include "utils/ui.hpp"

std::string get_env(const std::string& key, const std::string& def = "") {
    const char* val = std::getenv(key.c_str());
    return val ? std::string(val) : def;
}

// Comprueba si el usuario tiene permisos de staff
bool es_staff(const dpp::slashcommand_t& event) {
    auto perms = event.command.member.get_permissions();
    return (perms & dpp::p_manage_roles) || (perms & dpp::p_administrator);
}

int main() {
    std::string token = get_env("DISCORD_TOKEN");
    std::string guild_id_str = get_env("GUILD_ID");
    std::string db_path = get_env("DATABASE_PATH", "./aegis.db");

    if (token.empty()) {
        std::cerr << "[AEGIS] Error: Falta DISCORD_TOKEN" << std::endl;
        return 1;
    }

    Database db(db_path);
    if (!db.init()) {
        std::cerr << "[AEGIS] Error inicializando la base de datos" << std::endl;
        return 1;
    }

    dpp::cluster bot(token, dpp::i_default_intents | dpp::i_guild_members | dpp::i_message_content);
    bot.on_log(dpp::utility::cout_logger());

    bot.on_ready([&bot, &guild_id_str](const dpp::ready_t& event) {
        std::cout << "[AEGIS] Listo como " << bot.me.username << std::endl;

        std::vector<dpp::slashcommand> comandos;

        dpp::slashcommand perfil("perfil", "Gestionar fichas de miembro", bot.me.id);
        perfil.add_option(dpp::command_option(dpp::co_sub_command, "ver", "Ver tu perfil"));

        dpp::command_option crear_opt(dpp::co_sub_command, "crear", "Crear perfil de un miembro (solo staff)");
        crear_opt.add_option(dpp::command_option(dpp::co_user, "usuario", "Miembro al que se le crea el perfil", true));
        perfil.add_option(crear_opt);

        comandos.push_back(perfil);

        dpp::slashcommand tickets("tickets", "Sistema de tickets", bot.me.id);
        tickets.add_option(dpp::command_option(dpp::co_sub_command, "crear", "Crear un ticket"));
        comandos.push_back(tickets);

        dpp::slashcommand contrato("contrato", "Gestionar contratos", bot.me.id);
        contrato.add_option(dpp::command_option(dpp::co_sub_command, "crear", "Crear un contrato"));
        comandos.push_back(contrato);

        dpp::slashcommand roblox("roblox", "Verificación Roblox", bot.me.id);
        comandos.push_back(roblox);

        if (!guild_id_str.empty()) {
            dpp::snowflake guild_id = std::stoull(guild_id_str);
            for (auto& cmd : comandos) {
                bot.guild_command_create(cmd, guild_id);
            }
        } else {
            for (auto& cmd : comandos) {
                bot.global_command_create(cmd);
            }
        }
        std::cout << "[AEGIS] Comandos registrados" << std::endl;
    });

    bot.on_slashcommand([&bot, &db](const dpp::slashcommand_t& event) {
        std::string name = event.command.get_command_name();

        if (name == "tickets") {
            Tickets::crear_ticket(bot, db, event);
        }
        else if (name == "contrato") {
            Contratos::mostrar_formulario_contrato(event);
        }
        else if (name == "roblox") {
            Roblox::mostrar_formulario_verificacion(event);
        }
        else if (name == "perfil") {
            auto sub = event.command.get_command_interaction().options;
            if (!sub.empty() && sub[0].name == "crear") {
                // Solo staff puede crear perfiles
                if (!es_staff(event)) {
                    event.reply(UI::embed_error(
                        "Acceso denegado",
                        "Solo el personal del staff puede crear perfiles."
                    ));
                    return;
                }

                // Obtener el usuario objetivo
                dpp::snowflake target_id = 0;
                if (!sub[0].options.empty()) {
                    target_id = std::get<dpp::snowflake>(sub[0].options[0].value);
                }

                if (target_id == 0) {
                    event.reply(UI::embed_error("Error", "Debes especificar un usuario."));
                    return;
                }

                // Guardar el ID del usuario objetivo en el custom_id del modal
                dpp::interaction_modal_response modal("perfil_modal_" + std::to_string(target_id), "Crear perfil");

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
                        .set_label("Rango o posición")
                        .set_id("rango")
                        .set_type(dpp::cot_text)
                        .set_min_length(2)
                        .set_max_length(50)
                        .set_required(true)
                        .set_placeholder("Ej: Investigador, Recluta, Supervisor")
                );

                event.dialog(modal);
            } else {
                // Ver perfil (cualquiera puede ver el suyo)
                std::string descripcion =
                    "Ficha de miembro de la Fundación Aegis-Meridian.\n\n"
                    "Los perfiles son creados y gestionados por el personal del staff.";

                dpp::embed embed = UI::crear_embed_base("Perfil de miembro", descripcion);
                embed.add_field("Usuario", event.command.usr.username, true);
                embed.add_field("ID", std::to_string(event.command.usr.id), true);
                embed.set_thumbnail(event.command.usr.get_avatar_url());

                event.reply(dpp::message(event.command.channel_id, embed).set_flags(dpp::m_ephemeral));
            }
        }
    });

    bot.on_form_submit([&bot, &db](const dpp::form_submit_t& event) {
        if (event.custom_id == "contrato_modal") {
            Contratos::procesar_contrato(event);
        }
        else if (event.custom_id == "roblox_modal") {
            Roblox::procesar_verificacion(event, db);
        }
        else if (event.custom_id.rfind("perfil_modal_", 0) == 0) {
            // Extraer el ID del usuario objetivo
            std::string target_str = event.custom_id.substr(13);
            dpp::snowflake target_id = std::stoull(target_str);

            std::string nombre = std::get<std::string>(event.components[0].components[0].value);
            std::string rango = std::get<std::string>(event.components[1].components[0].value);

            std::string sql = "INSERT OR REPLACE INTO perfiles (user_id, nombre) VALUES ('"
                              + std::to_string(target_id) + "', '" + nombre + "');";
            db.execute(sql);

            std::string descripcion =
                "La ficha ha sido creada correctamente.\n\n"
                "Los datos quedan registrados en el sistema de la Fundación.";

            dpp::embed embed = UI::embed_exito("Perfil creado", descripcion);
            embed.add_field("Miembro", "<@" + std::to_string(target_id) + ">", true);
            embed.add_field("Nombre", nombre, true);
            embed.add_field("Rango", rango, true);

            event.reply(dpp::message(event.command.channel_id, embed));
        }
    });

    bot.on_guild_member_add([&bot](const dpp::guild_member_add_t& event) {
        auto user = event.added.get_user();
        if (!user) return;

        Roles::aplicar_cuarentena(bot, event.adding_guild.id, user->id);
        std::cout << "[AEGIS] Nuevo miembro: " << user->username << " → Cuarentena aplicada" << std::endl;
    });

    std::cout << "[AEGIS] Iniciando bot..." << std::endl;
    bot.start(dpp::st_wait);

    return 0;
}
