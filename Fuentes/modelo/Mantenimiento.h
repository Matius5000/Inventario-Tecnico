#pragma once      // evita que se incluya dos veces
#include <string> // para poder usar std::string

class Mantenimiento { // un mantenimiento que se le hizo a un equipo
public:
    int id;                  // id del mantenimiento
    int equipoId;            // id del equipo al que pertenece (llave foránea)
    std::string fecha;       // fecha en formato AAAA-MM-DD
    std::string descripcion; // qué se le hizo o qué falla
    std::string tecnico;     // quién lo atendió
    bool resuelto;           // true = resuelto, false = pendiente
};
