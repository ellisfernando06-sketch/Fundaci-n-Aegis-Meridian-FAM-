// ============================================
// Fundación Aegis-Meridian Bot
// Escrito 100% en C++20 (D++ / DPP + SQLite)
// ============================================

#include <dpp/dpp.h>
#include <iostream>
#include <cstdlib>
#include <string>
#include <vector>

#include "db/database.hpp"
#include "data/organigrama.hpp"
#include "services/autorizacion.hpp"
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

int main() {
    const std::string token = get_env("DISCORD_TOKEN");
    const std::string guild_id_str = get_env("GUILD_ID");
    const std::string db_path = get_env("DATABASE_PATH", "./aegis.db");

    if (token.empty()) {
        std::cerr << "[AEGIS] Error: Falta DISCORD_TOKEN" << std::endl;
        return 1;
    }

    Database db(db_path);
    if (!db.init()) {
        std::cerr << "[AEGIS] Error inicializando la base de datos" << std::endl;
        return 1;
    }

    dpp::cluster bot(
        token,
        dpp::i_default_intents | dpp::i_guild_members | dpp::i_message_content
    );
    bot.on_log(dpp::utility::cout_logger());

    bot.on_ready([&bot, &guild_id_str, &db](const dpp::ready_t& event) {
        std::cout << "[AEGIS] Listo como " << bot.me.username << std::endl;

        std::vector<dpp::slashcommand> comandos;

        dpp::slashcommand perfil("perfil", "Gestionar tu ficha de miembro", bot.me.id);
        perfil.add_option(dpp::command_option(dpp::co_sub_command, "ver", "Ver tu perfil"));
        perfil.add_option(dpp::command_option(dpp::co_sub_command, "crear", "Crear tu perfil"));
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
            const dpp::snowflake guild_id = std::stoull(guild_id_str);

            // Primero vincula los roles existentes; después registra comandos
            // y aplica la visibilidad privada de los comandos institucionales.
            Autorizacion::sincronizarMapaRoles(
                bot,
                guild_id,
                db,
                [&bot, &db, guild_id, comandos]() mutable {
                    for (auto& cmd : comandos) {
                        bot.guild_command_create(
                            cmd,
                            guild_id,
                            [&bot, &db, guild_id]
                            (const dpp::confirmation_callback_t& callback) {
                                if (callback.is_error()) {
                                    std::cerr << "[AEGIS] Error registrando comando."
                                              << std::endl;
                                    return;
                                }

                                const auto creado = std::get<dpp::slashcommand>(callback.value);
                                if (!Organigrama::comando_publico(creado.name)) {
                                    Autorizacion::configurarPermisosDiscord(
                                        bot, guild_id, creado, db
                                    );
                                }
                            }
                        );
                    }
                }
            );
        } else {
            std::cerr << "[AUTH] GUILD_ID no está configurado. "
                      << "Los comandos privados tendrán control interno, "
                      << "pero no se podrá configurar su visibilidad por rol."
                      << std::endl;

            for (auto& cmd : comandos) {
                bot.global_command_create(cmd);
            }
        }

        std::cout << "[AEGIS] Registro de comandos solicitado." << std::endl;
    });

    bot.on_slashcommand([&bot, &db](const dpp::slashcommand_t& event) {
        const std::string name = event.command.get_command_name();

        // Segunda barrera: nunca confiar únicamente en la visibilidad de Discord.
        if (!Autorizacion::verificar(event, db, name)) {
            Autorizacion::registrarDenegacion(
                db,
                std::to_string(event.command.usr.id),
                name
            );

            event.reply(
                dpp::message("No tienes una llave institucional autorizada para este comando.")
                    .set_flags(dpp::m_ephemeral)
            );
            return;
        }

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
            dpp::embed embed = UI::crear_embed_base(
                "Tu perfil",
                "Sistema de perfiles de la Fundación."
            );
            embed.add_field("Usuario", event.command.usr.username);
            embed.set_thumbnail(event.command.usr.get_avatar_url());
            event.reply(
                dpp::message(event.command.channel_id, embed)
                    .set_flags(dpp::m_ephemeral)
            );
        }
    });

    bot.on_form_submit([&bot, &db](const dpp::form_submit_t& event) {
        if (event.custom_id == "contrato_modal") {
            Contratos::procesar_contrato(event);
        }
        else if (event.custom_id == "roblox_modal") {
            Roblox::procesar_verificacion(event, db);
        }
    });

    bot.on_guild_member_add([&bot](const dpp::guild_member_add_t& event) {
        auto user = event.added.get_user();
        if (!user) return;

        Roles::aplicar_cuarentena(bot, event.adding_guild.id, user->id);
        std::cout << "[AEGIS] Nuevo miembro: " << user->username
                  << " → Cuarentena aplicada" << std::endl;
    });

    std::cout << "[AEGIS] Iniciando bot..." << std::endl;
    bot.start(dpp::st_wait);

    return 0;
}
