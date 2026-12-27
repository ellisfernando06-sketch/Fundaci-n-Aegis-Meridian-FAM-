#pragma once

#include <string>
#include <vector>
#include <map>

struct Rango {
    std::string nombre;
    std::string color;
    int nivel;
};

namespace Organigrama {
    inline const std::vector<Rango> rangos = {
        {"Director", "#FF0000", 10},
        {"Subdirector", "#FF5500", 9},
        {"Jefe de Departamento", "#FFAA00", 8},
        {"Supervisor", "#FFFF00", 7},
        {"Investigador Senior", "#00AAFF", 6},
        {"Investigador", "#00FFFF", 5},
        {"Personal", "#00FF00", 4},
        {"Recluta", "#888888", 3},
        {"Cuarentena", "#555555", 1}
    };

    inline const std::map<std::string, std::string> colores_faccion = {
        {"Aegis", "#1A1A2E"},
        {"Meridian", "#16213E"},
        {"Custodes", "#0F3460"}
    };
}
