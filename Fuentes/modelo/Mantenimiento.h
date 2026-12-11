#pragma once
#include <string>

class Mantenimiento {
public:
    int id;
    int equipoId; // id del equipo al que pertenece (llave foránea)
    std::string fecha;
    std::string descripcion;
    std::string tecnico;
    bool resuelto;
};
