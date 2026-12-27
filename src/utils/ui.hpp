#pragma once

#include <dpp/dpp.h>
#include <string>

namespace UI {
    constexpr uint32_t COLOR_AEGIS       = 0x1A1A2E;
    constexpr uint32_t COLOR_MERIDIAN    = 0x16213E;
    constexpr uint32_t COLOR_CUSTODES    = 0x0F3460;
    constexpr uint32_t COLOR_EXITO       = 0x2ECC71;
    constexpr uint32_t COLOR_ERROR       = 0xE74C3C;
    constexpr uint32_t COLOR_ADVERTENCIA = 0xF39C12;
    constexpr uint32_t COLOR_INFO        = 0x3498DB;

    inline dpp::embed crear_embed_base(const std::string& titulo, const std::string& descripcion = "") {
        dpp::embed embed;
        embed.set_title(titulo)
             .set_color(COLOR_AEGIS)
             .set_footer(dpp::embed_footer()
                 .set_text("Fundación Aegis-Meridian  ·  Custodes Veritatis")
                 .set_icon("https://cdn.discordapp.com/embed/avatars/0.png"));

        if (!descripcion.empty()) {
            embed.set_description(descripcion);
        }
        return embed;
    }

    inline dpp::embed embed_exito(const std::string& titulo, const std::string& descripcion) {
        auto embed = crear_embed_base(titulo, descripcion);
        embed.set_color(COLOR_EXITO);
        return embed;
    }

    inline dpp::embed embed_error(const std::string& titulo, const std::string& descripcion) {
        auto embed = crear_embed_base(titulo, descripcion);
        embed.set_color(COLOR_ERROR);
        return embed;
    }

    inline dpp::embed embed_info(const std::string& titulo, const std::string& descripcion) {
        auto embed = crear_embed_base(titulo, descripcion);
        embed.set_color(COLOR_INFO);
        return embed;
    }

    inline std::string separador() {
        return "\n\n";
    }
}
