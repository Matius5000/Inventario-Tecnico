#pragma once // evita que se incluya dos veces
#include <string>

class Equipo {
public:
    int id; // id del equipo (llave primaria)
    std::string tipo;
    std::string marca;
    std::string serie;  // número de serie (no se puede repetir)
    std::string estado;
};
