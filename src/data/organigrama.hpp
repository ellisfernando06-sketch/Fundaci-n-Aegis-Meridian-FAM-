#pragma once

#include <string>
#include <vector>

namespace Organigrama {

/*
 * Catálogo institucional FAM.
 *
 * Las llaves son niveles/grupos de acceso del BOT, no contraseñas ni códigos
 * que el usuario deba escribir. Cada llave se vincula a roles reales de
 * Discord. El acceso final se valida en el bot y, cuando está configurado,
 * también mediante permisos de comandos de Discord.
 */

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

inline const std::vector<Cargo> cargos = {
    {"ST.FUNDADOR", "Fundador", "Fundación"},
    {"ST.CO_CALIDAD", "Coordinación de Calidad", "Alta Gerencia"},
    {"ST.CO_ESTRATEGIA", "Coordinación de Estrategia", "Alta Gerencia"},
    {"DIR.GENERAL", "Dirección General", "Directiva"},
    {"ST.ADMIN_JEFE", "Administración Jefe", "Administración"},
    {"SEG.COMANDANTE", "Comandancia de Seguridad", "Comando Superior"},
    {"SI.GERENTE", "Gerencia de Seguridad Interna", "Gerencias"},
    {"INV.DIRECTOR", "Dirección de Investigación", "Direcciones"},
    {"INV.JEFE", "Jefatura de Investigación", "Jefaturas"},
    {"SI.JEFE", "Jefatura de Seguridad Interna", "Jefaturas"},
    {"INT.GERENTE", "Gerencia de Inteligencia", "Gerencias"},
    {"SI.SUPERVISOR", "Supervisor de Seguridad Interna", "Supervisión"},
    {"SI.INTERROGATORIO", "Área de Interrogatorio", "Seguridad Interna"},
    {"SI.AGENTE_CAMPO", "Agente de Campo", "Seguridad Interna"},
    {"SI.AGENTE", "Agente", "Seguridad Interna"},
    {"SI.INGRESO", "Personal en Ingreso", "Seguridad Interna"}
};

/*
 * Los comandos públicos no requieren llave institucional.
 * Los comandos privilegiados aparecen únicamente en las llaves autorizadas.
 * Fundación conserva supervisión institucional completa.
 *
 * Los nombres corresponden al catálogo histórico de comandos. Al registrar
 * los comandos C++ se deberá mantener esta misma clave de autorización.
 */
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
    "registro"
};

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
        "Coordinación institucional, supervisión y gestión de áreas.",
        {"ST.CO_CALIDAD", "ST.CO_ESTRATEGIA"},
        {
            "personal", "autorizacion", "area", "contrato", "contratos",
            "alerta", "briefing", "si", "finanzas"
        }
    },
    {
        "DIRECTIVA",
        "Directiva",
        "Dirección general y coordinación administrativa y operativa.",
        {"DIR.GENERAL"},
        {
            "personal", "autorizacion", "area", "contratos", "anomalia",
            "incidente", "alerta", "mision", "briefing", "sancion",
            "interna", "si", "finanzas"
        }
    },
    {
        "ADMINISTRACION",
        "Administración",
        "Gestión administrativa y expedientes del personal.",
        {"ST.ADMIN_JEFE"},
        {"personal", "area", "contratos", "sancion"}
    },
    {
        "COMANDO_SUPERIOR",
        "Comando Superior",
        "Coordinación de operaciones y supervisión de seguridad.",
        {"SEG.COMANDANTE"},
        {"incidente", "alerta", "mision", "briefing", "zona", "radio", "turno"}
    },
    {
        "GERENCIA_SI",
        "Gerencia de Seguridad Interna",
        "Gestión de Seguridad Interna y sus procedimientos.",
        {"SI.GERENTE"},
        {"incidente", "mision", "briefing", "sancion", "interna", "si", "zona"}
    },
    {
        "DIRECCION_INVESTIGACION",
        "Dirección de Investigación",
        "Supervisión de anomalías e investigaciones.",
        {"INV.DIRECTOR"},
        {"anomalia"}
    },
    {
        "GERENCIA_INTELIGENCIA",
        "Gerencia de Inteligencia",
        "Gestión de procedimientos de inteligencia interna.",
        {"INT.GERENTE"},
        {"interna"}
    },
    {
        "JEFATURAS",
        "Jefaturas",
        "Gestión de procedimientos autorizados de sus respectivas áreas.",
        {"INV.JEFE", "SI.JEFE"},
        {"incidente", "sancion", "interna", "si"}
    },
    {
        "SUPERVISION_SI",
        "Supervisión de Seguridad Interna",
        "Supervisión de las funciones ordinarias de Seguridad Interna.",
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
