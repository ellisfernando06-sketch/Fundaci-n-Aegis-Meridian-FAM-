#pragma once

#include <string>
#include <vector>

namespace Organigrama {

struct Cargo {
    std::string key;
    std::string nombre;
    std::string area;
};

struct LlaveAcceso {
    std::string key;
    std::string nombre;
    std::string descripcion;
    std::vector<std::string> cargos;
    std::vector<std::string> comandos;
};

/*
 * Las llaves son grupos institucionales de autorización del bot.
 * No son contraseñas ni códigos que los miembros deban introducir.
 * Se conceden mediante roles de Discord y se validan al ejecutar cada comando.
 *
 * Clasificación:
 * - Fundación: Fundador.
 * - Alta Gerencia: coordinaciones y todas las gerencias institucionales.
 * - Directiva: direcciones y administración.
 * - Comando Superior: mando operativo superior.
 * - Jefaturas y Supervisión: niveles funcionales de sus respectivas áreas.
 */

inline const std::vector<Cargo> cargos = {
    {"ST.FUNDADOR", "Fundador", "Fundación"},
    {"ST.CO_CALIDAD", "Coordinación de Calidad", "Alta Gerencia"},
    {"ST.CO_ESTRATEGIA", "Coordinación de Estrategia", "Alta Gerencia"},
    {"DIR.GENERAL", "Dirección General", "Directiva"},
    {"ST.ADMIN_JEFE", "Administración Jefe", "Directiva"},
    {"SEG.COMANDANTE", "Comandancia de Seguridad", "Comando Superior"},
    {"SI.GERENTE", "Gerencia de Seguridad Interna", "Alta Gerencia"},
    {"INT.GERENTE", "Gerencia de Inteligencia", "Alta Gerencia"},
    {"INV.DIRECTOR", "Dirección de Investigación", "Directiva"},
    {"INV.JEFE", "Jefatura de Investigación", "Jefaturas"},
    {"SI.JEFE", "Jefatura de Seguridad Interna", "Jefaturas"},
    {"SI.SUPERVISOR", "Supervisor", "Supervisión"},
    {"SI.INTERROGATORIO", "Área de Interrogatorio", "Seguridad Interna"},
    {"SI.AGENTE_CAMPO", "Agente de Campo", "Seguridad Interna"},
    {"SI.AGENTE", "Agente", "Seguridad Interna"},
    {"SI.INGRESO", "Personal en Ingreso", "Seguridad Interna"}
};

inline const std::vector<std::string> comandos_publicos = {
    "perfil",
    "ayuda",
    "organigrama",
    "llaves",
    "postulacion",
    "tickets",
    "tienda",
    "firma",
    "radio",
    "turno",
    "registro",
    "roblox"
};

/*
 * Los comandos incluidos en cada llave son la unión de las atribuciones
 * históricas correspondientes a los cargos que forman ese nivel.
 * Fundación conserva el acceso institucional completo.
 */
inline const std::vector<LlaveAcceso> llaves = {
    {
        "FUNDACION",
        "Fundación",
        "Acceso institucional completo y supervisión general del sistema.",
        {"ST.FUNDADOR"},
        {
            "personal", "autorizacion", "area", "contrato", "contratos",
            "anomalia", "incidente", "alerta", "mision", "briefing",
            "sancion", "interna", "si", "finanzas", "zona",
            "config", "config_roles", "config_llaves", "config_canales",
            "eliminar_roles", "bienvenida"
        }
    },
    {
        "ALTA_GERENCIA",
        "Alta Gerencia",
        "Reúne las coordinaciones y todas las gerencias institucionales.",
        {
            "ST.CO_CALIDAD",
            "ST.CO_ESTRATEGIA",
            "SI.GERENTE",
            "INT.GERENTE"
        },
        {
            "personal", "autorizacion", "area", "contrato", "contratos",
            "incidente", "alerta", "mision", "briefing", "sancion",
            "interna", "si", "finanzas", "zona"
        }
    },
    {
        "DIRECTIVA",
        "Directiva",
        "Reúne Dirección General, las direcciones institucionales y Administración.",
        {
            "DIR.GENERAL",
            "INV.DIRECTOR",
            "ST.ADMIN_JEFE"
        },
        {
            "personal", "autorizacion", "area", "contrato", "contratos",
            "anomalia", "incidente", "alerta", "mision", "briefing",
            "sancion", "interna", "si", "finanzas"
        }
    },
    {
        "COMANDO_SUPERIOR",
        "Comando Superior",
        "Mando superior y coordinación de operaciones de seguridad.",
        {"SEG.COMANDANTE"},
        {"incidente", "alerta", "mision", "briefing", "zona", "radio", "turno"}
    },
    {
        "JEFATURAS",
        "Jefaturas",
        "Gestión de procedimientos autorizados de sus respectivas áreas.",
        {"INV.JEFE", "SI.JEFE"},
        {"incidente", "sancion", "interna", "si"}
    },
    {
        "SUPERVISION",
        "Supervisión",
        "Supervisión funcional, sin limitar el nombre del nivel a un departamento.",
        {"SI.SUPERVISOR"},
        {"si"}
    }
};

inline const std::vector<std::string> estados = {
    "VISITANTE",
    "MIEMBRO",
    "VERIFICADO",
    "SUSPENDIDO"
};

inline const std::vector<std::string> niveles_autorizacion = {
    "N0", "N1", "N2", "N3", "N4", "N5"
};

inline const std::string color_fam = "#16213E";
inline const std::string color_fundacion = "#1A1A2E";
inline const std::string color_directiva = "#0F3460";

inline const LlaveAcceso* buscar_llave(const std::string& key) {
    for (const auto& llave : llaves) {
        if (llave.key == key) {
            return &llave;
        }
    }
    return nullptr;
}

inline const Cargo* buscar_cargo(const std::string& key) {
    for (const auto& cargo : cargos) {
        if (cargo.key == key) {
            return &cargo;
        }
    }
    return nullptr;
}

inline bool comando_publico(const std::string& comando) {
    for (const auto& nombre : comandos_publicos) {
        if (nombre == comando) {
            return true;
        }
    }
    return false;
}

inline bool llave_autoriza_comando(
    const std::string& llave_key,
    const std::string& comando
) {
    const auto* llave = buscar_llave(llave_key);
    if (!llave) {
        return false;
    }

    for (const auto& nombre : llave->comandos) {
        if (nombre == comando) {
            return true;
        }
    }
    return false;
}

} // namespace Organigrama
